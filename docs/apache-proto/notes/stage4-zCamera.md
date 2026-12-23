# Stage 4: gamez/zCamera (SOCOM 2 prototype)

Files: `src/gamez/zCamera/` (`camera.cpp`, `zcam_main.cpp`, `zcam_update.cpp`, `fov.cpp`, `zcam.h`).
Map rows: 64 deviating, 18 new, 5 removed, 12 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every deviating and new function with the target, also
what the emulator had not reached, and read the edits in the other modules. No fault in the module. One in zSeal, corrected: a
respawn in a network game attached the camera without resetting it, and it kept the parts of the seal that was gone.

Method: as for zSystem (`stage4-zSystem.md`): every function read in the instructions, then most of them compared by an emulated
R5900 (see Checks). Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**The camera hangs on an entity, not on a seal.** `CAppCamera` has three pointers now: `m_attached` (what it hangs on, a turret
too), `m_entity` (the seal, or the one who controls the entity) and `m_control`. `AttachToEntity` (0x211d40) sets them;
`ReattachToEntity` (0x212150) is a second name for it. The matrix comes from the entity's new virtual `GetMatrix`.

**Spectators.** Mode 6. `CTetherOrbit` (40 bytes, at +0x94) holds one of three states: a free camera within the mission's
extents, a seal that is followed and circled with the right stick (`Update`, 0x211390), and the mission's fixed cameras.
`SpectatorTick` (0x2118f0) is the buttons, `APSpectatorCam` (0x212ac0) the place, `SpectateNearestInView` (0x2115d0) takes the
seal nearest the view's middle line.

**A second tether, further away** (`GetFarThirdPersonCamPos` 0x215d70, `APTeatherAimCam` 0x212540): 49.5 behind instead of 28.

**Blending.** After a change of view or entity the eye and the point looked at go over from last frame's (`m_blend_view`,
`m_last_eye`, `m_last_aim`), by 6 dT a frame or over one second.

**The third-person camera** is raised 5.5 to 10, by the height of the root part (was always 10). First person: another place while
standing and while prone, the latter by the slope of the ground.

**The death camera** has a clock of its own, a pitch besides the yaw (-1.4 to -0.1), and turns at 2 rad/s (was 6.29). A button
ends the mission only after 5 s.

**Tick** is also a scheduler task (0x215480).

**`zdb::CCamera`.** The fields of view are set as full angles in degrees, through two new functions; the vertical one follows zVid's
picture. A new second argument leaves `m_tan` alone. New members: the camera's place in the world and the ground's reverb index. The
zoom's y holds the picture's aspect. `CAMERA_PARAMS` has a track `FOG_COLOR`. New: `WorldToScreenPoint`, `Project`,
`RestoreParams`. `Update` widens the planes by the screen's offset, in double, without the statics of the release. Gone:
`SetNearClip` and `SetFarClip` as functions of their own, and `GetFogVisibility`.

## Guesses

- Names: `GetMatrix`, `CTetherOrbit` as one class with all its members, `Reset`, `short_tether_ease`, `short_tether_ease_time`,
  `spectator_speed`, `attached_first_pos` and its two companions, `DeltaPitch`, `m_attached`, `m_control`, `m_death_time`,
  `m_attach_changed`, the `m_blend_*` and `m_last_*` members, `m_world_pos`, `m_reverb_index`, the argument `setTan`, and in
  zFTS `CSpectatorCam`'s members, `m_freefly_min`, `m_freefly_max`, `m_spectator_cams`.
- `BlendView`, `OwnSealDead`, `ResetSpectatorZoom`, `SealOfEntity` and `IsPlayerControl` are our own helpers, for what the target
  has inline several times.

## Quirks of the target kept in the source

- `Update` divides the clip matrix's [1][1] by the clip volume's width (0x210c20), where the release took the height.
- `SetVerticalFOVDegrees` and `SetHalfVerticalFOVRadians` ignore their angle; the horizontal one counts.
- Nothing in this build sets the mode of `APTeatherAimCam`, and nothing sets `short_tether_ease` to 1, which it tests for.
- `SpectateNearestInView` does not read its first argument, and compares with a distance that one path leaves from the seal before.
- `ClipCameraChord` leaves the eye unclipped when the chord hits the turret the player sits on.
- `GetDynamicsControl` off: no tick at all. The peek decays by the hardware timer, not by dT.
- Pointers used untested: `m_control` in the three transitions, `m_control` in `SpectatorTick` and `APSpectatorCam`, `m_entity` in
  `GetFirstPersonCamPos` when the camera hangs on nothing. The port does not go on in the transitions, and `Tick` returns when the
  camera hangs on nothing outside the spectator's and the network's mode (`SOCOM_PORT`).

## Where the source stands apart from the map

- `CMatrix::Transform(CPnt3D *, int)` (0x255100) is owned by `camera.cpp` in the map. It is inline in `zmath_matrix.h` and has
  its mark there; compared with the release's 0x1ecbf0, only the order of loads and nops and two stack slots differ.
- The data map pairs `dilr0` to `dilr3` one place off. They are at 0x563510, 0x563570, 0x5635d0 and 0x563630.
- Three members of `theMission` (0x584698, 0x5846a4, 0x5846b0) are in the map of this module; they are in `zfts.h`.
- The parts of static vectors, the guards that are gone and the compiler's tables are named in the mark of what they belong to, or at
  the end of the unit.

## Touched outside the module

None of this has a mark. Behaviour stays as it was, except where noted.

- `zEntity/zentity.h`: the virtual `GetMatrix`; `CEntityCtrl::m_throttle` has a fourth element, 0 from the constructor.
- `zVehicle/zvehicle.h`: `CTurret::GetMatrix`.
- `zBody/zbody.h`: `GetFirstPersonCamPos` is a friend (it reads `m_state`).
- `zFTS/zfts.h`, `fts_mission.cpp`: `CSpectatorCam`, `CSpectatorCamList::GetCam` (0x223eb0), three members of `CMission`. Nothing fills them.
- `zFTS/fts_net_persona.cpp`: `CZPersonaState::IsSpectator`, interim: nobody is one. So nothing of the spectator runs yet.
- `zSeal/seal_sensors.cpp`: the body of `GetFogVisibility` as a local helper for `ComputeVisibility`, which SOCOM 2 no longer has.
- `zSeal/seal_create.cpp`: `ReCreate` calls `ResetDeathCam` before `AttachTo` (0x2d4d18, 0x2d4d48). `AttachToEntity` keeps the old
  parts while the death camera is turned by hand, and the new seal is built at the old one's address.
- `zGrid/grid_clutter.cpp`: `CClutterList::Render` reads `m_world_pos`, as 0x24cf3c does.
- `Apps/FTS/game/thezoom.cpp`, `hud/hud_missioncams.cpp`: the zoom is read from the aspect's x, as SOCOM 2 does; its y is no longer
  the zoom alone.

## Owed by other modules

- zFTS: `CMission::Read` (0x2237f0) for `Free_Fly_Camera_Extents` and `Scenic_Views`, the constructor's -1 and 1 for the extents.
- zFTS, zUI: `IsSpectator` (0x239e00): the persona's bit 0x10000, `CZOnlineLobby::IsJoiningAsSpectator` for the player.
- zNode: `CWorld::GetIntersects` with a third argument (0x2632f0). Until then `ChordIntersects` in `camera.cpp` sets the walk's flag.
- zSeal: `CSealCtrl::TickAimPitch` (0x2cfbc0) sets throttle 3 (0x2cfe3c, 0x2cfedc); ours does not yet, so the death camera's and the
  orbit's pitch stay. It matters for the player's death too: `UpdateDeathCamState` calls it (0x214cc4) and reads the element right
  after (0x214d78); by the instructions the target may leave the death sequence there without the stick. The AI writes it as well
  (0x2aabfc), so `CSealCtrlAi::m_throttle_goal` needs a fourth element;
  the spectator's branches of `ReCreate` (0x239e00, `MakeGhost`, 0x295fb0);
  after getting on and off a turret (0x28bd08, 0x28b790) the blend over one second; `ComputeVisibility` out, and the helper with it.
- zEntity: `GetMatrix` for the other entities, and its place in the vtables.
- Apps/FTS: `CCoreState::Init` (0x4b19e0) adds `CAppCamera::Tick` as a task. `ResetZoom` (0x4b58e0), called when the HUD is set up again and
  in its destructor: without it a camera in first person stays there after `AttachTo` until the next zoom.

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zCamera` and the other listed modules:
  ok. `--all`: exit 0. `literals.py`: 0 off.
- An emulated R5900 (untracked), the target's instructions against our compiled source, on random states; the result, the calls to
  other modules with their arguments and all of `CAppCamera`, `CCamera` and the unit's statics were compared.
  - `camera.cpp`: 29 functions, 40 or 45 runs each in the last pass and at least as many before. No difference; at most 1.6e-5 (relative above 1, absolute below),
    where the port's own `libvu0.c` rounds otherwise than the SDK. Of the target's own instructions the runs reached at
    least 93 of 100 in each function; in `UpdateDeathCamState` 547 of 596 (runs that start in its later states).
  - `CCamera` and `fov.cpp`: 24 functions, 85 runs each, `Update` 125. No difference, bit for bit.
  - Left out of the count: runs in which the target itself reads through NULL.
  - The test finds faults: of 8 changes made on purpose 5 were seen at once, 2 after a tighter limit and a start value nearer to
    the edge. The last had hit the constructor, which is not run; the same change in `AttachToEntity` was seen.
  - Replaced by stand-ins on both sides: what lies outside the module, among it `GetIntersects`, `GetIntersectBatch`, `GetAltitudes`,
    `PartInSpace`, `GetCam`, `CNode`'s functions, the trigonometry and the double arithmetic.
- Only read, not run: the `CmdParse`, `CmdBegin` and `CmdTick` functions, both `InsideMidPlane`, `GetLandmarkFarPlane`, the
  constructors and destructors of `CAppCamera`, the static initialiser.
- `diff4.py` on every function marked "compiler only" or "source unchanged".
- Every directory of `src/` that includes a changed header compiled with the port's compiler: no failure. The changed files with
  `SOCOM_PORT_TRACE` once more with the trace on: no error.
- The test hooks that include a changed header: 33 of 35 compile. `spawn/hook_spawn.cpp` reads private members of `CDynTexList`, and
  `wall/hook_wall.cpp` wants two macros that its own script gives it; neither comes from this module.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.

## Open points

- Not run in PCSX2.
- In the port `CCamera::m_ClipSet` is not on a 16-byte boundary (`CPnt4D` is not an aligned type there, it is in the target). Our
  code reads it with ordinary loads only.
