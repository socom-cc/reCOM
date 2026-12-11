# Stage 4: gamez/zBody

Files: `src/gamez/zBody/body.cpp`, `zbody.h` (`zbody_main.cpp` unchanged); the blend and homing
classes are declared in `src/gamez/zAnim/zanim.h`. Map rows: 73 exact, 17 deviating, 5 new
(`notes/small-1.md`). Worker `socom-release-stage4-w7`, 2026-11-28.
Second agent: `socom-release-stage4-check-k9`, 2026-11-28: matches the release.

Method: both executables' instructions side by side (the objdump listings of the comparison,
`build/release/check-zArchive`), every callee and data address mapped through `function-map.tsv`
and `data-map.tsv`. The new homing member was found from the blend's stores (Clear, Reset, the
pool's constructor) and its one reader, CZSealBody::HomingTick. Addresses without a tag are the
prototype's.

## Layouts

### CBody (vtable)

The table at 0x471a80 has 3 slots, the release's at 0x4893a0 has 4: `~CBody` (+0x8), `NullNode`
(+0xc), `GetRootPart` (+0x10, pure), and `BodySetState` (+0x14, new). PopBlend calls it through
the table (0x1e3664 (release)). `zbody.h`: `virtual void BodySetState(int)`, with a mark, and the
four virtuals declared in the tables' order (see "Corrected on the way"). The data members did
not move (BodyAddAnim: `m_body_anims` +0x24, `m_body_parts` +0x30 in both).

### CHoming (64 bytes, 68 in the release) and CZBodyAnimBlend (132 bytes, 136)

Proven by `operator new(136)` in `RTArray<CZBodyAnimBlend>`'s constructor (0x1e580c (release), was
132) and the stores of the inline CHoming constructor there, of CZBodyAnimBlend::Clear, Reset and
CBody::PushBlend. The blend's members before its homing (+0x44) did not move.

| prototype | release | member | evidence |
|---|---|---|---|
| homing +0x0 | +0x0 | `m_refpt_m` | unchanged |
| homing +0xc | +0xc | `m_blend` | unchanged |
| homing +0x10 | +0x10 | `m_norm_w` | unchanged |
| - | homing +0x1c (blend +0x60) | `m_tick_count` (new; guess: the name and `s32`) | `sw zero,96` in Clear 0x1e116c, Reset 0x1e23d8, PushBlend 0x1e37fc, the pool constructor 0x1e5868 (release); `lw / addiu 1 / sw` at blend +96 at the end of CZSealBody::HomingTick 0x2af438 (release) |
| homing +0x1c | +0x20 | `m_int_w` | Clear stores the zero vector at blend +100..+108 (0x1e114c (release)), was +96 |
| homing +0x28 | +0x2c | `m_refvec_m` | blend +112 (was +108) |
| homing +0x34 | +0x38 | `m_target_refpt_m` | blend +124..+132 (was +120..+128) |

### CZSIScriptCommon

Already in its release layout (`stage4-zSoftImage.md`). The zBody readers compile unchanged with
the byte members: Propagate, IsDone, Reset, CBlendOverlay::IsTriggerTime and Tick, new
ACTIVE_ANIM::SetTime, TrueLoopTime, Setup, BodyAddAnim (all `lb 4` / `lb 5` / `lb 6` / `lb 7`).

## Deviating

| release | prototype | function | instructions | source |
|---|---|---|---|---|
| 0x1e40c0 | 0x1e2cd0 | `CBody::BodyAddAnim` | a fifth argument (t0): `< 0` -> `Load(name, false)`, else `Load(index)` (0x1e4128); for a common whose `m_objects_ready` is set, no GetObject: the parts are walked beside the common's object list (+0x34, the index stepped for NULL parts too, nothing pushed) and the base part is `m_root_part_id` (`lb 7`, 0x1e42f4); otherwise as before, plus `m_root_part_id = ` the "skel_root" part's id (`sb` at 0x1e43bc); the root id ends in the anim's `m_basepart` (+0x1c, 0x1e4504) | as the release; `CZBodyAnim(name, index)` in `zbody.h`; port: the walk's read is bounded by the vector's size (the release reads unbounded; no effect, a ready common gets no push) |
| 0x1e36e0 | 0x1e25e0 | `CBody::PushBlend` | the old top's homing is reset inline after its anims lose flag 0x40 (0x1e3788..0x1e3840) | as the release |
| 0x1e3440 | 0x1e2350 | `CBody::PopBlend` | `BodySetState(m_state)` through the vtable (was `sb` to `m_state`) | the virtual call |
| 0x1e3030 | 0x1e1f50 | `CZBodyAnim::Setup` | `sqrt.s` inline (was `jal sqrtf`); byte loads of the common | compiler only (mark) |
| 0x1e2c20 | 0x1e1b40 | `CZBodyAnim::TrueLoopTime` | `lb 5` (was `lh 4`) | source unchanged |
| 0x1e27c0 | 0x1e1700 | `CBlendOverlay::Trigger` | only `m_state = out ? -1 : 1` for an idle overlay; no Snap, no interpolation time for the body (84 bytes, was 332) | as the release |
| 0x1e2590 | 0x1e1210 | `CBlendOverlay::Tick` | at the end no Snap and no blend time (the stack's Top is read and dropped, 0x1e267c); otherwise `SetTime(m_ovlyT / m_tf)` (0x1e2604, 0x1e2708): the time without the unlooped `(n-1)/n` share, where the prototype set the wrapped loop-share time | as the release |
| 0x1e24b0 | 0x1e1030 | `CBlendOverlay::IsTriggerTime(float, float)` | one bound: running out `now - step <= t` (0x1e2548), forwards `!(now + step < t)` (0x1e2568); no start bound, no wrap (212 bytes, was 480) | as the release |
| 0x1e2440 | 0x1e0fc0 | `CBlendOverlay::CallbackTick` | the callback pointer is loaded and tested again before the `jalr` (0x1e2474) | the second test |
| 0x1e2190 | 0x1e0b20 | `CZBodyAnimBlend::Reset` | three calls of SetTime (0x1e2238, 0x1e232c, 0x1e235c) for the inline time setter; the homing's new counter zeroed | `ACTIVE_ANIM::SetTime`; the counter |
| 0x1e1f40 | 0x1e08d0 | `CZBodyAnimBlend::CallbackTick` | the blend callback's pointer tested again before the call (0x1e1f94) | the second test |
| 0x1e1c90 | 0x1e0620 | `CZBodyAnimBlend::IsDone` | done only past the end: forwards when `t > m_quitT` (`c.le t, quitT` false, 0x1e1d74; the prototype: `t >= m_quitT`), backwards when `t < 0` (`c.lt`, 0x1e1d58; the prototype: `t <= 0`); `lb 5` | `!(t <= m_quitT)`, `t < 0` |
| 0x1e1a90 | 0x1e0420 | `CZBodyAnimBlend::Propagate` | `lb 5` (was `lh 4`) | source unchanged |
| 0x1e1920 | 0x1e0170 | `CZBodyAnimBlend::Synch` | the anim and every overlay: `SetTime(v)` (0x1e1a1c, 0x1e1a34), was inline (356 bytes, was 680) | as the release |
| 0x1e1720 | 0x1dff80 | `CZBodyAnimBlend::ThisFoot` | `cvt.w.s` inline (was `j fptosi`) | compiler only (mark) |
| 0x1e10b0 | 0x1df920 | `CZBodyAnimBlend::Clear` | `sw zero,96` (the new counter); the later homing vectors 4 bytes further | the counter |
| 0x1e57a0 | 0x1e42d0 | `RTArray<CZBodyAnimBlend>::RTArray` | `operator new(136)`; the CHoming constructor's new zero store | no fence (compiler-made): follows the header |

Sure: all seventeen; each diff is complete (word diffs for the equal-length rows, the release
listing read whole for the rest).

## New

Names from `new-function-names.md` (rows 33 to 37), the user's decisions (`approved-names.tsv`).

| release | name | what it does | source |
|---|---|---|---|
| 0x1e29d0 | `ACTIVE_ANIM::SetTime(float)` | wraps t into [0, 1]; `m_tfrac`, `m_script_wt` (t * frames, minus its floor), `m_a`, `m_b = m_a + 1`; an unlooped anim with `m_b >= frames` stops on the last frame (`m_a = frames - 1`, fraction 0, 0x1e2aa8). Callers Synch, Reset, CBlendOverlay::Tick | between ACTIVE_ANIM::Clear and ClearOverlays (descending file order) |
| 0x1e3b70 | `CBody::PopBlendTo(unsigned int)` | reads Top, then PopBlend while `depth < m_top + 1` (unsigned); returns the last result. Caller CZSealBody::PushBlend | between BodySetState and PushBlend |
| 0x1e3c20 | `CBody::BlendPose(int, float)` | SmoothAnims for one part (unbounded index): a blending part moves w toward its saved pose (Scale, Add, Slerp). Caller zSeal 0x277ec0 (release). guess: the argument order: the caller passes the part id in a1 and the weight in f12, and integer and float argument registers are assigned independently, so the binary cannot settle it | between SmoothAnims and GetAnimById |
| 0x1e3dd0 | `CBody::ApplyPose()` | every part with a node: CZBodyPart::Orient inline (SetPosition, SetRotation). Caller CSealCtrlAi::SetAiEnabled | between Snap / SavePose and SmoothAnims |
| 0x1e3e80 | `CBody::SavePose(int)` | Snap for one part (unbounded index): `m_saved_pos = m_pos`, `m_saved_rot = m_rot`. Caller zSeal 0x277ce0 (release) | between Snap and ApplyPose |

The four CBody functions are declared after the class's fenced region in `zbody.h`, SetTime inside
ACTIVE_ANIM's.

Names brought to the user's decisions on 2026-12-04 (rows 33 to 37; BlendPose's argument order
stays a guess).

## Statics and data

None changed in the source. The module's ten data rows are called exact in the data map, but two
rows are wrong by the map's own size arithmetic (for the data-map tool): `0x4893a0 __vt__5CBody`
says exact at 20 bytes, while the release's table has the new slot +0x14 and is 24 bytes; and
`0x48a4a0 __vt__4CSnd` (zSound's row) is 48 bytes in the release, not 44 (the new slot +0x2c).

## Touched outside the module

- `src/gamez/zAnim/zanim.h` (zAnim, not yet worked): CHoming's new `m_tick_count` and the three
  moved members with `release:` marks, the constructor zeroes the new member; CZBodyAnimBlend's
  size comment. The classes are this module's (body.cpp defines the blend's methods) but are
  declared in zAnim's header.
- `src/gamez/zSeal/seal_cfg.cpp` (zSeal, not yet worked; compile-only, no mark): the two calls of
  BodyAddAnim pass the release's fifth argument: ReadMotionRdr `-1` (line 345; `li t0,-1` at
  0x28a874 (release)), AnimSetup `other->m_pCommon->m_archive_index` (line 552; `lh 14` at
  0x28a478 (release)). Done with zSeal (2026-12-10): seal_cfg.cpp:ReadMotionRdr / AnimSetup (marked by part A).
- `docs/release/notes/stage4-zBone.md`: its open point on the by-index share now says that zBody
  and zSeal pass the index.
- The zSeal sound literals (`seal_ai.cpp`, `seal_control.cpp`, `seal_airesponse.cpp`): listed in
  `stage4-zCharacter.md`.

## Other modules must follow

- **gamez/zSeal**: `CZSealBody::BodySetState` (0x288ad0 (release)) is now an override of the
  virtual (the release's secondary table gained it); the port already declares
  `void BodySetState(int)`, so it overrides without an edit, and PopBlend reaches it.
  CZSealBody::HomingTick (0x2aed50 (release)) increments `m_homing.m_tick_count` at its end
  (0x2af438); so does a second homing tick, the new 0x2ae7a0 (release; no owner in the map;
  `lw / addiu 1 / sw` at +0x60, 0x2aed20 (release)); AlignForClimb (0x2add80 (release)) zeroes it
  with the other homing members (0x2ae208). No reader tests the counter. The CBody part's table
  inside CZSealBody (0x489a4c (release)) has at +0x14 the compiler-made this-adjusting thunk
  0x25ef90 (release) (`j 0x288ad0; addiu a0,a0,-0x110`), new and without an owner in the map;
  its slot +0x20 is BodySetState 0x288ad0 itself. New callers: CZSealBody::PushBlend calls PopBlendTo; new 0x277ce0 calls SavePose;
  new 0x277ec0 calls BlendPose; CSealCtrlAi::SetAiEnabled calls ApplyPose. The snapshot and
  blend time that CBlendOverlay::Trigger and Tick no longer do: see whether their zSeal callers
  (BlendOverlayPreTick, the overlay step split out of Tick_0 into 0x27b620 (release)) do them now. Done with zSeal (2026-12-10): seal_body.cpp:PushBlend / BlendOverlayPreTick / FinishWeaponChange; seal_anim.cpp:SavePartPoses / BlendPartPoses; seal_ai.cpp:SetAiEnabled (ApplyPose); seal_env.cpp:HomingTick.

## Behaviour risks for stage 5

Nothing was run in an emulator.

- Overlays (BlendOverlayPreTick): Trigger and Tick no longer snap the body or start the
  interpolation; until zSeal's callers are worked an overlay starts and ends without the blend. Done with zSeal (2026-12-10): seal_body.cpp:BlendOverlayPreTick, FinishWeaponChange (0x27b620).
  The overlay's time now goes to SetTime without the `(n-1)/n` share, and SetTime clamps an
  unlooped anim at its last frame.
- CBlendOverlay::IsTriggerTime tests one bound only: an overlay callback whose time is anywhere
  before the step's end (forwards) fires at the first tick; it fires once (cleared after).
- IsDone needs the step to pass the quit time (strictly), one frame later in an exact hit.
- PopBlend now calls CZSealBody::BodySetState (it tells the seal's controller) where the
  prototype stored the state directly.
- BodyAddAnim for a ready common takes the base part from `m_root_part_id`; a common read
  through `CZSIScript::Read(CZAR&, int)` has byte 2 of the file's frame word there (normally 0,
  not -1; `stage4-zSoftImage.md`), so a later add without a "skel_root" object gets base part 0.

## Corrected on the way, not release changes

- `zbody.h` declared CBody's virtuals as GetRootPart, NullNode, ~CBody (and BodySetState), but
  both executables' tables (0x471a80; 0x4893a0 (release)) hold ~CBody at +0x8, NullNode at +0xc,
  GetRootPart at +0x10 (pure, 0), and the release's BodySetState at +0x14. GetRootPart and
  NullNode were declared above the class's fenced region; they now follow `~CBody` inside it, with
  BodySetState after them. No fence or annotation line moved; `audit source-baseline --strict`
  passes.

## Checks

- `python tools/release/srcmarks.py --check gamez/zBody`: ok; marked 16 deviating (2 compiler
  only, 2 source unchanged), 5 new; one note (the pool constructor is compiler-made, without a
  fence). `--all`: ok for every listed module.
- Audits `docblocks`, `source-trace`, `guard provider`, `source-baseline --strict`,
  `progress audit --strict`: pass.
- Port compile sweep (pinned toolchain): `units` 241 of 241; the port link
  (`link: exit=0 undefined=0 multiple=0`).
