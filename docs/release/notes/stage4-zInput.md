# Stage 4: gamez/zInput

Files: `src/gamez/zInput/zin_main.cpp`, `zin_keyboard.cpp`, `zin_cheats.cpp`,
`remote_control.cpp`, `zinput.h`. Map rows: 23 deviating, 2 new, 12 removed, 24 exact
(`notes/zInput.md`). Worker `socom-release-stage4-w14`, 2026-11-29.

Second agent: `socom-release-stage4-check-k15`, 2026-11-29: matches the release; the tuner edit in zUI corrected to stick 1, and the data pairs after m_pads settled and re-marked.

Method: as stage4-zGrid.md; CPad's offsets mapped by a register-blind diff (proto +0x24.. +64,
+0xf8.. +80) to separate layout from code; the CRemoteCtrl vtable read from both images.
Addresses without a tag are the prototype's.

## Layouts

`CPad` (constructor 0x21f4f0, Flush 0x21f3f0, Tick 0x21d820 (release)); 404 -> 500 bytes
(`new 500`, CreatePad 0x21d22c (release)):

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| +0x00 - +0x22 | same | m_port ... m_state | |
| - | +0x24 | `f32 m_pressure[16]` (new; guess: the name) | memset 64 in Flush 0x21f468; UpdateButton stores pressure / 255 at +0x24 + 4b (0x21d690 (release)) |
| +0x23 / +0x33 | +0x64 / +0x74 | `m_singleClick`, `m_doubleClick` (not accessed in either) | by position |
| +0x44 | +0x84 | `m_click[16]` | SetButtonState, Get*Click (+132) |
| +0x84 - +0xf7 | +0xc4 - +0x137 | m_DmaBuf ... m_RightStickDilated (+64) | constructor, Tick |
| - | +0x138 | `f32 m_inertiaStick[4]` (new; guess) | zeroed 0x21f5b8, Tick 0x21e70c (release) |
| +0xf8 - | +0x148 - | m_DataIsGood ... m_deadTime (+80) | Tick, CheckStickVelocity |
| +0x154 | +0x1a4 | `m_stickType[2]`, stride 32 -> 40 | 0x21f620, GetDeadZone (release) |

`CStickType` 32 -> 40 bytes (ReadControlFile 0x21f060 (release)):

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| +0x00 - +0x1d | same | m_minStickVelocity ... m_dilate | |
| - | +0x1e | `bool m_inertiaEnable` (new; stick 1 only; guess) | 0x21f124, Tick 0x21e648 (release) |
| - | +0x20 | `f32 m_inertia` (new; 1.0; SetPreset 0.75 / 0.5 / 0.25) | 0x21f0bc, SetPreset +452 (release) |
| - | +0x24 / +0x25 | `bool m_responseCurve[2]` (new; x, y; stick 1 only; guess) | 0x21f128, Tick 0x21e21c (release) |

The new CStickType members are public (zAnim and zUI touch m_inertia). `CRemoteCtrl`: vtable
slots +0x5c / +0x60 are new empty overrides (below). CCheat and CCheatList are gone. In the port
GCC's CPad layout differs from the executables' where it did before; not imitated.

## Deviating

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x21d190 | 0x2194e0 | `CInput::DeletePad` | the destructor in place, the pad kept (no delete, no NULL) | as the release |
| 0x21d1d0 | 0x219530 | `CInput::CreatePad` | an open pad returned; a closed one re-constructed in place, new (500) only for none; a failed open runs pad 0's destructor in place | as the release (placement new) |
| 0x21d450 | 0x219770 | `IOPRebootHandler` | CreatePad's new body inline twice | source unchanged |
| 0x21d5b0 | 0x219850 | `CPad::UpdateButton` | third argument, the pressure byte; `m_pressure[b] = p * (1/255)` (a function-local static and its guard, 0x48d804 / 0x48d808 (release)) | `UpdateButton(PAD_BUTTON, u32, float)` |
| 0x21d720, 0x21d780, 0x21d7d0 | 0x2199a0, 0x219a00, 0x219a50 | `SetButtonState`, `GetDoubleClick`, `GetSingleClick` | m_click +64 | source unchanged |
| 0x21d820 | 0x219aa0 | `CPad::Tick` | the response curve gated by `m_responseCurve[axis]`; then per axis with curve and `m_inertiaEnable` an inertia step: `keep = 0.87 + 0.13 i`, `step = dt + (1 - dt)(1 - keep)` (1 for dt > 1), times `1 / (0.5 + i)` for i > 0.5; the axis moves from its last value by at most step, saturated, kept; UpdateButton gets `m_InData[8..19]` as pressures (0 for START, SELECT, L3, R3); `fabsf` / `cvt.w.s` for the double fabs / fptosi | as the release |
| 0x21ec70 | 0x21aa50 | `CPad::Dilate` | the axes compare as `(int)fabsf` (truncated): the ratio stays 1 unless one axis reaches 1, so the scale is mostly sqrt(2) before the clamp; float sums | as the release (quirk kept) |
| 0x21ee00 | 0x21ac30 | `CheckStickVelocity` | layouts only | source unchanged |
| 0x21f060 | 0x21ae80 | `CStickType::ReadControlFile` | power 1 / 3 (was 2 / 2); the new members (stick 1: inertia on, both curves) | as the release |
| 0x21f140 | 0x21af40 | `CPad::SetPreset` | constant 0.65 / 0.82 / 1.0, power 3, dead zone 0.3 / 0.16 / 0.16, inertia 0.75 / 0.5 / 0.25 | as the release |
| 0x21f210 / 0x21f230 | 0x21afe0 / 0x21b000 | `GetDeadZone` / `SetDeadZone` | layouts; the scale at 0x48c8f0 (release) | source unchanged |
| 0x21f260 / 0x21f300 | 0x21b1d0 / 0x21b210 | `GetSensitivity` / `SetSensitivity` | a two-piece map (< 0.5: x 0.6; else 0.3 + 1.4 (s - 0.5)) and its inverse; the upper bound a static 1.0 | as the release |
| 0x21f380 | 0x21b240 | `CPad::~CPad` | `m_open = 0` after the close | as the release |
| 0x21f3f0 / 0x21f4f0 | 0x21b2b0 / 0x21b3a0 | `Flush` / the constructor | pressures cleared; inertia values zeroed | as the release |
| 0x21f780 | 0x21bc20 | `GetKeyReadThisFrame` | libusbkb: a report (GetInfo, Sync, Read, Sync) once the last is used up, while keyboard 0 is connected; one key code per call; shift / ctrl / alt / caps lock from it; no repeat, no Apple / num lock | as the release |
| 0x21f8e0 | 0x21be90 | `InitKeyreadStuff` | `sceUsbKbInit(&1)`, `sceUsbKbSetCodeType(0, 0)` | as the release |
| 0x2e0200 | 0x2ce220 | `CRemoteCtrl::PostMortemPreTick` | CZSealBody's m_time_of_death further (zSeal) | source unchanged |
| 0x2e02f0 | 0x2ce310 | `CRemoteCtrl::PreTick` | far: `TeleportTo(&goal_pos, &goal_quat)` (slot +0x3c; was SetPosition, quaternion copy, ResetAltitude); near: more than 5 off in height sets `m_get_new_altitude`, the received height no longer forced, `UpdatePosW` after the move (zEntity's compile edit, now marked); the position read from the cache (GetPosW) | as the release |

The CRemoteCtrl vtable (0x489db0 (release), data map deviating) is marked in
`remote_control.cpp`.

## New and removed

New: 0x2e01d0 `CRemoteCtrl::OnMissionStart`, 0x2e01e0 `OnMissionEnd` (rows 66 / 67, the user's
decisions), empty inline overrides in `zinput.h`, marked there.

Removed (fences kept, marks under them): `CPad::GetAcceleration` (inlined at its call sites as
`1 - m_inertia`), `CPad::SetAcceleration`; `CCheat::Update`, `CCheat::TickAll` (and, without
source, `CCheatList`'s destructor and `__sinit_zin_cheats.cpp`); zin_keyboard.cpp's RPC wrappers
`sceUsbKeybdInit`, `GetInfo`, `Read`, `GetLocation`, `Sync` and `GetNewKeyPress` (libusbkb does
their work). The release's `-m`-only command line (zUtil / Apps-FTS) has nothing to do with
these 12.

Added by zFTS (part B, 2026-12-03): `CPad::GetButtonState(PAD_BUTTON) const`, an inline in
`zinput.h` returning `m_state[button]`, layout neutral. The release emits it out of line at
0x20de70 (release) inside fts_controller.cpp (the user's name, row 53; its new mark is in
fts_controller.cpp, the map's owner); GetPitchStickPosDilated and GetFwdBackStickPos call it.

Names brought to the user's decisions on 2026-12-04 (rows 66, 67).

## Statics

- zin_main.cpp (release .sdata from 0x48c8e0: m_pads 8 bytes, 0.5, 1.0, 2.0, -1, 1, -1, 1, -1,
  1, -1, 1, -1, 1): `min_sensitivity` is the same object at 0x48c8e8 (a deviating row whose size
  range takes in the next word: marked `source unchanged`); `max_sensitivity` 1.0 at 0x48c8ec has
  no row of its own (inside min_sensitivity's range: an address comment, no mark);
  `deadZoneScaleFactor` 0x48c8f0 and `@640 - @643` 0x48c8f4 - 0x48c900 are exact pairs (no
  marks); `@662 - @665` follow; the new 0x48c914 / 0x48c918 are the -1 / 1 of Tick's inertia
  saturate (0x21e784 / 0x21e788 (release)): the map has a row for 0x48c918 (`new`, marked) but
  counts 0x48c914 in `@665`'s size range, so 0x48c914 is named in the comment beside that mark;
  UpdateButton's static scale and guard 0x48d804 / 0x48d808 (new).
- zin_keyboard.cpp: removed newKeyPress, the six key flags, cdUsbKeybd, sdata, info, location,
  kdata, oldKeyPress$595, repeatTimer$598, repeatTimeout$601, the guards init$596 / init$599 and
  `lastKeys$643` (0x474e60, with GetNewKeyPress, named in its mark); new the report `kbdata` at
  0x4efd80 (release): a USBKBDATA_t, led +0x0, mkey +0x4, len +0x8, keycode (u16) +0xc,
  sceUsbKbRead's buffer (0x21f80c (release)); its word +0 lies in m_DmaBufArray's row, the rows
  0x4efd84 / 0x4efd88 / 0x4efd8c are marked; and the next-code index with its guard 0x48d80c /
  0x48d810.
- zin_cheats.cpp: removed cheatTimer, m_list, @691.

## Touched outside the module

- `src/Apps/FTS/hud/hud_pausemenu.cpp` (compile only): the `CCheat::TickAll` call deleted, as the
  release's HudTick.
- `src/gamez/zAnim/zanim_menu.cpp` (compile only): UISetStickPreset's `GetAcceleration(1)` is
  `1 - m_stickType[1].m_inertia`, the release's inline read (pad +0x1ec).
- `src/gamez/zUI/zui_tuner.cpp` (compile only): CStickAccelerationTuner writes
  `m_pads[0]->m_stickType[1].m_inertia = 1 - value`, keeping the prototype tuner's stick 1. The
  release's CStickInertiaTuner::UpdateUIVar (0x3c0b30 (release)) writes `1 - value` to the
  inertia of the stick in its +0x8 member (pad +0x1c4 + 40 x stick); InitSystemTuners
  (0x3c12d0 (release)) builds one tuner per stick (+8 = 0 at 0x3c167c, +8 = 1 at 0x3c184c
  (release)).
- `src/gamez/zMPEG/playpss.cpp` (this worker's zMPEG): playPss calls CInput::Tick and reads pad
  0's m_Data.
- `port/compat/usbkb_offline.c`, `port/compat/include/libusbkb.h` (new): offline libusbkb
  (Init, SetCodeType, GetInfo, Read, Sync): no keyboard connected; ps2sdk has no libusbkb.

## Other modules must follow

- **gamez/zUI**: CStickAccelerationTuner becomes CStickInertiaTuner (its own vtable, RTTI and
  "STICK_INERTIA") with the stick in its +0x8 member; InitSystemTuners builds the sensitivity,
  inertia and dead-zone tuners twice, one set per stick (+8 = 0: 0x3c15e4, 0x3c167c, 0x3c1714;
  +8 = 1: 0x3c17b0, 0x3c184c, 0x3c18e8 (release)); the sensitivity and dead-zone tuners per stick
  are owed too. Done (zUI part B, stage4-zUI-b.md).
- **gamez/zAnim**: UIStoreOptions' read of the inertia (zInput.md names it a GetAcceleration site;
  the port source has no such call there). Done (zAnim part C, 2026-12-04: both commands share
  UiApplyStickPreset, which writes STICK_INERTIA).
- **gamez/zSeal**: CSealCtrl's OnMissionStart / OnMissionEnd stay virtual at +0x5c / +0x60;
  CZSealBody's layout (m_time_of_death, m_kit) as read by name here.

## Behaviour risks for stage 5

- The right stick (stick 1) now has power 3, the inertia step and the new presets; the left stick
  power 1, no curve. Dilate mostly scales by sqrt(2) and clamps (the truncated compare).
- A pad that fails to open is closed in place but stays allocated; CreatePad re-runs the
  constructor on it.
- The soft keyboard returns one key code per call from the library's report, no key repeat; in
  the port no keyboard is ever connected.
- Remote seals teleport through TeleportTo and ask for a new altitude instead of taking the
  received height.

## Corrected on the way, not release changes

None.

## Checks

- `srcmarks.py --check` gamez/zGrid, gamez/zMPEG, gamez/zInput: ok; `--all`: ok for every listed
  module.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit source-baseline --strict`,
  `progress audit --strict`: pass.
- Port sweep (pinned toolchain, whole): `units total 241 ok 241 fail 0`; link: `exit=0
  undefined=0 multiple=0`.
