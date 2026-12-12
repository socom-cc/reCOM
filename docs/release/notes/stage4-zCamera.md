# Stage 4: gamez/zCamera

Files: `src/gamez/zCamera/zcam.h`, `zcam_main.cpp`, `zcam_update.cpp`, `camera.cpp` (`fov.cpp`
and `zcamera.h` needed nothing). Map rows: 43 exact, 34 deviating, 4 new, 2 removed
(`notes/small-2.md`, section gamez/zCamera). Worker `socom-release-stage4-w11`, 2026-11-29.

Second agent: `socom-release-stage4-check-k12`, 2026-11-29: matches the release; the particle fog in zParticle, finished here, matches too (all four draws).

Method: both executables' instructions side by side (objdump of the pinned toolchain over
0x1e4400..0x1ec700 and 0x1e5900..0x1ee000 (release), and the whole images for the data and
layout scans; callees and data mapped through `function-map.tsv` and `data-map.tsv`; gp-relative
data with the prototype's gp 0x47cbf0 and the release's 0x494670); class layouts from the
prototype's DWARF types in Ghidra (`socom.elf`, read only). Addresses without a tag are the
prototype's.

## Layouts

`zdb::CCamera` is 1376 bytes in the release (1312 in the prototype; `operator new` before the
constructor at 0x233160 and 0x31abb0 (release), `changed-layouts.tsv`). CAppCamera (212 bytes)
keeps every offset; the CCamera and CAppCamera vtables are exact pairs (64 and 16 bytes,
`data-map.tsv`), so their virtual declarations stay.

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| +0x2b8 | +0x2b8 | `m_RangeScale` | GetScaledRangeSquared (exact pair) reads +0x2b8 in both; SetZoom writes it (0x1eccb4 (release)) |
| - | +0x2bc | `m_lod_multiplier` (new; guess: name) | the prototype's padding before m_mtxSet (+0x2c0 in both); CmdTickParams' LOD_MULTIPLIER and RESTORE_PARAMS write it (0x1e7374, 0x1e7380, 0x1e758c (release)), CmdBeginParams saves it (0x1e76a0 (release)), SetZoom divides it (0x1ecca0 (release)), the constructor sets 1 (0x1e8fb0 (release)) |
| - | +0x510, +0x520 | `m_vu_fog[2]` (new; guess: name) | the constructor's array loop to +0x530 (0x1e8ca4 (release)); InitAltFog 0x1e9370 (release) and Update (0x1e9acc.. (release)) copy m_fog_alt (+0x4d0) there, then the defaults and m_fogA / m_fogB; the particle draws load them as vf17 / vf18 (0x2384d0 (release)) |
| - | +0x530, +0x540 | `m_vu_fog_b[2]` (new; guess: name) | the loop to +0x550 (0x1e8cc8 (release)); written with the first block; no reader found in the release |
| +0x510 | +0x550 | `m_type` | `sb a1` in Update (0x1e947c (release)) |
| +0x514 | +0x554 | `m_fovMask` | TestFOV (0x1e61a8 (release)), the constructor (0x1e9278 (release)), CPipe::RenderAtom (zRender) |

The header's member order now follows DWARF (m_Zmin / m_Zmax after m_screenConstant, m_RangeScale
after m_landmark_far_plane); see "Corrected on the way". The far-clip test of CPipe::RenderWorld
(zRender) compares +236 with +240: they are `m_mid_plane` and `m_far_plane` in the header (the
constructor's inline SetFarClip writes +240 and the guard band's far limit +0x49c, its mid
plane +236; tag_CAMERA_PARAMS starts at +0xc0 after the 192-byte CNode).

## Deviating

| release | prototype | function | instructions | source |
|---|---|---|---|---|
| 0x1e8ba0 | 0x1e7780 | `CCamera::CCamera` | the inline SetHalfHorizontal / SetHalfVerticalFOVRadians first (so m_scrZ takes m_vecClipVolume[0] before it is set, 0x1e8d74 (release)); then near 4, far 300, mid 300, landmark far 300 (the prototype: near 1 and far 150 times CWorld::m_scale, after the screen, no mid or landmark far); the fog range from the far plane; m_lod_multiplier 1 after m_RangeScale; InitAltFog after the fog rows (0x1e90a4 (release)) | as the release |
| 0x1e9450 | 0x1e7f30 | `CCamera::Update` | the near plane point: the near normal scaled by a guarded static 0.05 (0x48d480 / guard 0x48d484 (release)), not by m_near_plane; InitAltFog inline after the altitude rows; m_type +0x550; CMatrix::operator() inline | as the release (`static f32 nearPush`; guess: name) |
| 0x1e9be0 | 0x1e85f0 | `CCamera::GetFogVisibility` | sqrt.s inline | compiler only |
| 0x1e59a0 | 0x1e44c0 | `CCamera::TestLandmarkFOG` | sqrt.s inline; CMatrix::operator() inline (removed) | compiler only |
| 0x1e5bc0 | 0x1e4710 | `CCamera::GetLandmarkFarPlane` | two sqrt.s inline; the world's landmarks and grid 16 bytes further (CWorld, zNode, by name); CMenuState::Init calls it too | compiler only |
| 0x1e5d50 | 0x1e4910 | `CCamera::InsideMidPlane(CNode*)` | sqrt.s inline | compiler only |
| 0x1e6160 | 0x1e4d20 | `CCamera::TestFOV` | m_fovMask +0x554 | source unchanged |
| 0x1e6240 | 0x1e4e00 | `CCamera::theta_x_z` | two fabsf calls and add.s (the prototype: fptodp, fabs twice, dpadd, dptofp) | compiler only; the source now writes `fabs(dx) + fabs(dz)` on the floats, which gives both (the zMath convention) |
| 0x1e6990 | 0x1e5570 | `CCamera::CmdTickParams` | LOD_MULTIPLIER and RESTORE_PARAMS write +0x2bc (m_lod_multiplier), not m_RangeScale; ZAnim and the world camera addresses | as the release |
| 0x1e75e0 | 0x1e61c0 | `CCamera::CmdBeginParams` | SAVE_PARAMS keeps +0x2bc | as the release |
| 0x1e7720 | 0x1e6300 | `CCamera::CmdParseParams` | _calloc line 343 (was 334); string addresses | as the release |
| 0x1e8950, 0x1e88d0, 0x1e8820, 0x1e8740, 0x1e86a0 | 0x1e7530, 0x1e74b0, 0x1e7400, 0x1e7320, 0x1e7280 | `CmdParseRelease`, `CmdParseAcquire`, `CmdParseIndoorsTest`, `CmdParseSetRegions`, `CmdParseGetRegions` | _calloc lines 171, 187, 216, 241, 273 (were 162, 178, 207, 232, 264) | as the release |
| 0x1ed260 | 0x1eb9a0 | `CAppCamera::CmdParse3rdPersonTest` | _calloc line 412 (was 421) | as the release |
| 0x1ede60 | 0x1ec580 | `GetNearestIntersectCamPoint` | camera-type 1 hits skipped within 2.5 (was 5) | as the release |
| 0x1ed470 | 0x1ebbb0 | `CAppCamera::ClipCameraChord` | every 3 is 0.5 (the overshoot 0x1ed508, the pull back and its minimum 0x1ed70c, the probe length 0x1ed880, the up / down probes 0x1ed904, the up / down offsets 0x1edcb0, the final distance 0x1edd3c (release)); the held tether test < 3 (was 6, 0x1ed684 (release)); SetCameraCollideFlagRequired(peek == 0 ? true : false) before the chord and (false) at the end (the prototype: true, false back to back when the peek was 0); sqrt.s inline; the seal's m_carry +36 (by name) | as the release |
| 0x1ed050 | 0x1eb7a0 | `CAppCamera::CAppCamera` | DeltaRot = 0 after the seal is taken (0x1ed1ac (release)); sqrt.s inline | as the release |
| 0x1eccc0 | 0x1eb420 | `CAppCamera::AttachTo` | DeltaRot = 0 after the seal is taken (0x1ece54 (release)); sqrt.s inline; a dead `move a1,zero` branch before FindPart("skel_root") (0x1ece28..0x1ece2c (release): the compiler's, no source) | as the release |
| 0x1ecc90 | 0x1eb3f0 | `CAppCamera::SetZoom` | m_RangeScale = m_lod_multiplier / zoom (was 1 / zoom) | as the release |
| 0x1ec970 | 0x1eb0d0 | `CAppCamera::FTSTick` | sqrt.s inline | compiler only |
| 0x1ec820 | 0x1eafc0 | `GetFirstPersonCamPos` | the eye's y gains max(0, 6 * the camera's matrix [2][1]) before Y_FP_OFFSET (0x1ec8e4..0x1ec910 (release)) | as the release |
| 0x1ec5c0 | 0x1ead60 | `CAppCamera::GetThirdPersonCamPos` | sqrt.s inline; m_fwdlook +48 (by name) | compiler only |
| 0x1ec340, 0x1ec0b0 | 0x1eaae0, 0x1ea850 | `ThirdToFirstPersonTransition`, `FirstToThirdPersonTransition` | the seal's m_node (+12), m_fwdlook (+48), m_aim_point (+64), CSealCtrl's m_aimPitch (+4) further | source unchanged |
| 0x1ebf70 | 0x1ea710 | `CAppCamera::TickCameraWiggle` | past the duration only the echo ends: the screen offset is no longer zeroed (0x1ebfac (release)) | as the release |
| 0x1eb9b0 | 0x1ea200 | `CAppCamera::APLookAt` | m_node +12, m_aimPitch +4 (by name) | source unchanged |
| 0x1e9ef0 | 0x1e8860 | `CAppCamera::APFirstPersonCam` | m_node +12, m_fwdlook +48 (by name) | source unchanged |
| 0x1ea120 | 0x1e8a90 | `CAppCamera::APTeatherCam` | the death chord's start read from the seal at +0x1c (the inline GetPosW, zEntity) instead of the virtual; off the death camera the tie drops 8 when the seal is the player's, not alive and not in water, in single player (0x1ea270..0x1ea2f4 (release)); the ground test is UpdateRegions inline | as the release (the call to UpdateRegions; `GetPosW()` by name) |
| 0x1ea3d0 | 0x1e8cb0 | `CAppCamera::GetTetherCamPoints` | a paused game skips only GetDeadCamPoints; without the death camera a y rotation of -0.8 pi * dT while the seal's state is dead (which already started the death camera, so 0), wrapped to [-pi, pi], turns the eye (0x1ea488..0x1ea54c (release)); the forward look is turned by that matrix too (0x1ea614 (release)) | as the release |
| 0x1ea7c0 | 0x1e8fc0 | `CAppCamera::GetDeadCamPoints` | viewing the killer: DeltaRot += dT * 0.8725 * 1.5 * -(toEye . (fromKiller.z, 0, -fromKiller.x)) (0x1ea8d8..0x1eaae0 (release)); the acosf, the side test, the 1.146 gain, the dead zone and the doubling are gone; the killed and killer positions from +0x1c (GetPosW, by name); sqrt.s inline | as the release |
| 0x1eac50 | 0x1e9620 | `CAppCamera::UpdateDeathCamState` | the first flash 0.2 / 0.1 / 0.2 (faded was 0.2); the killer flash 0.2 / 0.1 / 0.2 (was 0.3 / 0.2 / 0.2); 2.5 s on the killer (was 2.8); back at the body the part is "spinelo" (0x4647b8 (release); was skel_root), DeltaRot = 0 and the fast heartbeat loop starts; the orbit's first and third flashes from function-local guarded statics 1 / 0.1 / 0.3 (were 0.9 / 0.1 / 0.5 and 1.1 / 0.2 / 0.5); the dark pauses at brightness 1 (were 0.8, 0.4) and 1 s / 0.5 s (were 3 s), the medium and the slow loop after them; the end fades in a static 1 s (was 0.01); DeltaRot = 0 after the other two re-targets | as the release; the heartbeat start a local lambda (port), StopHeartbeat's body inline in the release |

## New functions

| release | name | what it does | placed |
|---|---|---|---|
| 0x1e9370 | `CCamera::InitAltFog` (name: the user's decision, row 40) | copies m_fog_alt into m_vu_fog and m_vu_fog_b; with the altitude fog off their rows' y are -10000 and 0.001; w = m_fogA / m_fogB; called by the constructor, inline in Update | `zcam_update.cpp`, between Update and UpdateDirectionalFog (the file runs in falling address order) |
| 0x1ebc30 | `CAppCamera::UpdateRegions` (name: the user's decision, row 39) | the ground under the camera (not a seal) gives SetCameraCanSeeRegions, m_AboveMaterial and, with a poly, m_IsInside: APTeatherCam's tail | `camera.cpp`, between Tick and WiggleScalar; caller CZHudMissionCams::HudTick 0x405a40 (release) |
| 0x1e9e80 | `LoadHeartbeatSounds` (guess: name, sheet 2 row 288) | GetSoundByName of SND_HEARTBEAT_SLOW_LOOP, _MEDIUM_LOOP, _FAST_LOOP into three statics, then StopHeartbeat's body | `camera.cpp`, after APFirstPersonCam; callers CMission::ReOpen_Load 0x1fa0d0, CMission::Open 0x1fab38 (release) |
| 0x1e9e40 | `StopHeartbeat` (guess: name, sheet 2 row 287) | stops and releases the playing instance, clears it | `camera.cpp`, last; caller CMission::ReOpen_Unload1 0x1fa420 (release) |

All four names are provisional (the sheets' `ok` cells are empty); the marks are plain `new`
marks, the guesses are said at the declarations in `zcam.h`.

Names brought to the user's decisions on 2026-12-04 (rows 39, 40): `InitFogAlt` is now
`InitAltFog`, and both marks and declarations name the decision; the two heartbeat names stay
provisional.

## Removed functions

- `CCamera::GetScaledZSquared` (0x1e4820): its only caller, CPipe::CAlpha::Add, takes
  GetScaledRangeSquared at that place (zRender did that already). Definition and declaration
  deleted, the fence and a removed mark stay.
- `CMatrix::operator()(u32, u32) const` (0x1e45f0): inlined in the release; it is already an
  inline member in `zmath.h` (zMath), so TestLandmarkFOG's call stays and srcmarks lists it as a
  note (no fence at the base).

## Statics

| release | what | mark |
|---|---|---|
| 0x48d480, 0x48d484 | `nearPush` (0.05) and its guard, in Update | at the static (zcam_update.cpp) |
| 0x48d48c (in the map's appCamera row, size unconfirmed), 0x48d490, 0x48d494, 0x48d498 | `heartbeat_slow`, `heartbeat_medium`, `heartbeat_fast`, `heartbeat_instance` (guess: names) | at their definitions (camera.cpp) |
| 0x48d4ac (in the map's DeltaAim row) .. 0x48d4e0 | UpdateDeathCamState's seven guarded statics (`fadeOut`, `faded`, `fadeIn` twice, `endFade`; guess: names) and their guards | at the statics |
| 0x464760, 0x4647b8 (.rodata) | "SND_HEARTBEAT_MEDIUM_LOOP", "spinelo" (the slow and fast names at 0x464740 / 0x464780 (release) have no rows of their own) | at the heartbeat_medium static and at the "spinelo" re-target |

init$1115, appCamera and DeltaAim are size-only rows (no mark).

## Touched outside the module

- zParticle, `src/gamez/zParticle/zparticle_buf.cpp`: the waiting place finished.
  `ParticleFogWord` has the release's body: at each of the four draws the release loads vf20 =
  the projected position vector with the screen w word as w (lwc1 / swc1 from the
  RotTransPers result: Draw 0x2384b0, DrawRotated 0x238868, DrawXZ 0x238cb4, DrawStreaked
  0x239410 (release), the last with the tail's position and the head's w), vf17 / vf18 from
  thePipe.m_camera +0x510 / +0x520, `vcallms 0x80`, `vnop`, and later `qmfc2.i` of vf14
  (0x238550, 0x23896c, 0x238e60, 0x2394c4 (release)). The port writes it in the helper
  (GCC inline asm in the style of `int_bbox.cpp`; the vector and the camera's qwords through
  16-byte aligned locals since CPnt4D is not 16-aligned in the port; `sll 0` sign-extends the
  word). The four draw marks say so; `srcmarks.py --check gamez/zParticle`: ok.
- `docs/release/notes/stage4-zParticle.md` (the waiting line, the risk line, the Draw row) and
  `stage4-zRender.md` (the zCamera line): "done with zCamera, 2026-11-29".

## Other modules must follow

- Apps/FTS/hud, `hud_missioncams.cpp`: CZHudMissionCams::HudTick calls
  `CAppCamera::UpdateRegions` (0x405a40 (release)). Done (Apps/FTS/hud part A, 2026-12-04).
- zFTS, `fts_mission.cpp`: CMission::Open and ReOpen_Load call `LoadHeartbeatSounds`,
  ReOpen_Unload1 calls `StopHeartbeat` (addresses above). Until then the heartbeat loops are
  NULL and the death camera plays none.
- Apps/FTS/state, `st_menu.cpp`: CMenuState::Init calls `CCamera::GetLandmarkFarPlane`
  (0x395f18 (release)).
- zEntity (in progress by `socom-release-stage4-w12`): the release reads the seal's position
  at CEntity +0x1c directly in APTeatherCam and GetDeadCamPoints (the cached position that the
  release's GetPosW 0x1effc0 (release) stores there); this module calls `GetPosW()` by name.
- zSeal: CZSealBody's m_carry (+36), m_lastkiller_id, m_fwdlook (+48), m_aim_point (+64) and
  CSealCtrl's m_aimPitch (+4), m_input_enabled (+8) are used by name; `m_inwater` is bit 7 of
  the byte at +3974 (release), the paired Prone_0 tests the same bit (0x2815b8 (release)).
- zNode: CWorld's m_landmarks / grid 16 bytes further (by name). The port's CWorld has
  `CGrid* m_grid` where DWARF embeds the grid at +1648 (both executables read the extents at
  world +1668 / +1684 (release)); not changed here.

## Mark check

`srcmarks.py --check gamez/zCamera`: ok (34 deviating, 4 new, 1 removed, 20 data marks; notes for
CMatrix::operator() and three size-only data rows). Nine functions carry their stub / body fence
line twice in a row at the stage 4 base (9ac50df2): GetLandmarkFarPlane, theta_x_z,
find_convex_hull_xz, UpdateFrustum (zcam_main.cpp), APTeatherCam, GetTetherCamPoints, Tick,
GetThirdPersonCamPos, FTSTick (camera.cpp). The fences may not change; the tool counts such
copies as one fence, and the deviating marks sit between the two copies.

## Behaviour risks for stage 5

- The camera's planes start at near 4 / far 300 regardless of CWorld::m_scale (the world's
  load normally sets them again: SetNearClip / SetFarClip from 0x1bf63c.. (release)); m_scrZ is
  taken from an unset m_vecClipVolume[0] in the constructor until the world sets the field of
  view (0x1bf5f4 (release)), as the release does.
- CAMERA_PARAMS' LOD_MULTIPLIER no longer changes the range scale at once: it takes effect at
  the next SetZoom (m_RangeScale = m_lod_multiplier / zoom).
- The third-person camera stays 0.5 (was 3) off walls and may now be stopped by camera-collide
  surfaces (the flag is on during the chord while the peek is 0).
- The first-person eye rises up to 6 when looking down.
- After a wiggle the screen offset keeps its last value (the release no longer zeroes it).
- The death camera: other flash timing, the heartbeat loops (once zFTS loads them), the orbit
  toward the killer without the old acos steering (multiplayer only), the tie point 8 lower for
  the dead player's seal before the death camera starts.
- The particles are fogged now (zParticle), through the release's VU0 routine and the camera's
  m_vu_fog; not yet seen in an emulator.

## Corrected on the way, not release changes

- CCamera's member order: m_Zmin / m_Zmax sit after m_screenConstant (+0x470 / +0x474) and
  m_RangeScale after m_landmark_far_plane (+0x2b8), as DWARF and every access in both
  executables have them; the header had the three after the static members.
