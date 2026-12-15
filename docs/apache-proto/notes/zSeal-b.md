# Stage 2: the game module zSeal, list b (2026-12-14)

List `gamez/zSeal-b`, made with `python tools/release/compare.py --lane apache-proto --lists
gamez/zSeal` (sheet with `--sheet "gamez/zSeal" --list b`) at HEAD b8f7d5c3. The pairing is the
lane's map (`compare.py --lane apache-proto`, see `comparison-start.md`). Checked by
`apache-proto-check-g22`, who did not write the tool. The list covers four owner files:
`seal_ai.cpp` (0x2988f0-0x2a8cd0), `seal_tasks.cpp` (0x304080-0x313f90, 0x329df0-0x329ea0 and its
static initialiser), `seal_command.cpp` (0x2c9c80-0x2cd830) and `seal_weapon.cpp`
(0x314090-0x3155c0). Rows as the map has them:

| list | exact | deviating | weak | unsure | new | removed | rows |
|---|---|---|---|---|---|---|---|
| zSeal b | 4 | 155 | 8 | 6 | 85 | 24 | 282 distinct: 281 uncertain, 15 sampled, 14 of the sampled rows also in the uncertain part |

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is
the SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first.
Both executables were decoded with `tools/release/`, with scratch scripts in
`build/apache-proto/check-g22/`:

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words);
- call lists were compared through the map, and every paired caller's two call lists were aligned
  to see whether SOCOM 1's call falls on the same call place;
- vtables were read slot by slot through RTTI and aligned (`CAiState` family, `CSealCtrlAi`,
  `CZSealBody`);
- the task commands were matched by name through `CZAnimMain::AddCmd` (SOCOM 1 0x1c5a50, SOCOM 2
  0x1e72a0), slot by slot (parse, begin, tick, end);
- arguments at call places were followed in registers where a pair turned on them (the states
  pushed, the forwarders' arguments).

Ghidra was not needed. Every committed pair in the four owner ranges was cross-checked, not only
the sample.

## What changed between SOCOM 1 and SOCOM 2

- **The AI state stack moved into an object.** `CSealCtrlAi`'s state list is now an object at
  +0x40c, and the stack operations became forwarders in 0x329df0..0x329ea0 that pass
  (this+0x40c, this, ...) to bodies at 0x32b960..0x32bea0:
  - `PushAiState(AI_STATE, bool)` is 0x329df0 (a `CanPushAiState` check, then 0x32bea0), the twin
    of `SetAiState` 0x329d90. The tool paired it with `taskFindParam`, which SOCOM 2 inlines.
  - `PopAiState(AI_STATE)` is 0x329ea0 and `PopAiState()` is 0x329e90; the tool left both new.
  - 0x329e50 (only caller `StateTick`) is new; 0x329e70 was settled new earlier.
- **Task commands.** `RegisterCommands` (0x313570) registers the 33 shared commands in the same
  slots.
  - `ai::DOOR` became `ai::DRAIN`: its End and Tick keep SOCOM 1's bodies (0x312810, 0x312930),
    with new Begin and Parse (0x312a60, 0x312b80).
  - `ai::ACTION` and `ai::SPECIAL` are gone.
  - New commands `ai::TURRET` (0x304b20, 0x304da0), `ai::GROUP` (0x30ee00..0x30f620, helper
    0x3106c0) and `ai::CREATE` (0x312f00, 0x313120); `ai::LOOKAT` gains an End (0x30cde0).
  - Inlined: `taskFindParam`, `CTSignal::GetSignalByName`, `CAiMap::region::GetTypeName`.
  - `CTParam::Tick`'s parameter switch is split out (0x30a570). It compares through two new
    templates: the float one is SOCOM 1's `taskParamCompare` (0x313f90, values now by reference),
    the int one is new (0x313ed0).
- **Vtables.**
  - The `CAiState` vtable has 18 slots (was 13): new +0x14 and +0x3c..+0x48, with defaults
    0x2989b0 and 0x298a20..0x298a50. `CAiSPursue` and `CAiSGrenade` override two of them
    (0x29c200, 0x29d750).
  - `CSealCtrlAi` has 43 slots (was 40). `PerformCollisionActions` (+0x7c) and `GetJumpFlag`
    (the last slot, +0xa4) are gone; +0x90..+0x9c and +0xa4 are new. `OnActionButton` keeps +0x78
    and is 0x2b2ce0, an empty function; the tool's `OnActionButton` 0x2a0e90 and
    `PerformCollisionActions` 0x2a0f40 are two new accessors.
  - `CZSealBody::GetFirepointNode` (0x315090) is now reached only through slot +0x34 of the
    `CZSealBody` vtable at 0x5541f0.
- **Cover and look.** `CSealCtrlAi::FindCoverLoc` is 0x2a00b0 and `FindPeekDir` is 0x2a0200; the
  new 0x29ff60 wraps `CAiMap::FindLookLoc` + `FindPeekDir` for `CAiSPursue::Tick`. The tool paired
  them one place off.
- **Reworked or moved.**
  - `DoReaction` is 0x2a1800 (grew; the tool left it new).
  - `GetDefaultRouteBias` is inlined into both `SetRoute` overloads; 0x2a2970, the tool's partner,
    is a new path helper.
  - `PostSoundEvent` now posts through `CreateAiEvent`.
  - A fire-parameter dispatcher (0x29f8f0) now calls `ComputeThrowFireParams` and
    `ComputeProjectileFireParams`.
  - `SetReturnVelocity`, `CanProneAim`, `SetHoldFire`, `SetValve`, `CanAttack(CEntity*)`,
    `CAiRange::Init`, `PushEventState` and the float `GetAiAware` are gone.
- **Layouts.** Fields moved: `CAiState` members by +0x24, `CSealCtrlAi` route fields by +0x38,
  `CZSealBody` weapon-wait fields by +0xf4 and the aim vectors by +0x2e0. The `CSealCtrlAi`
  awareness float moved back, from +0xc0 to +0xb4.
- **New command UI code in `seal_command.cpp`.**
  - Display names, help texts and code names (0x2c9d00..0x2ca8d0).
  - Team-letter locations (0x2cacf0).
  - Reticule targeting (0x2caf40..0x2cb0e0).
  - `AllowCommand` helpers (0x2cc810..0x2ccd70, 0x2cd630).

## The 0.70 line

The paired rows of the list, every one checked:

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 44 | 40 | 4: 0x2a00b0 (0.050), 0x30a570 (0.093), 0x2a2970 (0.169), 0x329df0 (0.290) |
| 0.30 to 0.50 | 84 | 84 | 0 |
| 0.50 to 0.70 | 37 | 34 | 3: 0x2a0e90 and 0x2a0f40 (0.500), 0x29ff60 (0.586) |
| 0.70 and above, in the list (4 exact, 3 deviating) | 7 | 7 | 0 |
| 0.70 and above, sampled | 1 | 1 | 0 (0x306e80, 0.724) |
| sampled below 0.70 (also counted in the bands above) | 14 | 13 | 1 (0x329df0) |
| committed pairs in the owner ranges outside the list (cross-check) | 37 | 36 (26 in full, 9 in part, 1 without evidence of that kind) | 1 (0x298a60, 0.217) |

Low similarity measured the compiler change and moved fields, not identity. For example,
`SetStance` is 0.000: it is still a wrapper of `DoSetStance` (now a tail call), and 10 of its 21
call places agree. Most wrong pairs are one place off, a pattern the tool is known to have:

- a wrapper paired instead of its body (`FindCoverLoc`, `FindPeekDir`, `GetDefaultRouteBias`);
- a forwarder taken for an inlined function (`PushAiState` for `taskFindParam`);
- an 8-byte vtable entry taken for a new accessor at the old place (`OnActionButton`,
  `PerformCollisionActions`).

## Checked rows

- **`seal_tasks.cpp` range (77 pairs).**
  - 67 task callbacks, each confirmed by its `AddCmd` registration: the same command name, in the
    same slot.
  - The two DOOR rows: confirmed by body and place instead.
  - `RegisterCommands` itself, which agrees on all 33 shared registrations.
  - `get_param`, `get_state_fixup` and `CTPlay::Create`: confirmed by call place and calls.
  - `taskParamCompare`: confirmed by its switch.
  - The three state-stack forwarders: confirmed by call places.
- **`seal_ai.cpp` (77 pairs, plus `OnActionButton` 0x2b2ce0).** Confirmed by vtable slots (the
  `CAiState` family, `CSealCtrlAi`, `CRemoteCtrl`), by call places, and by calls through the map.
  - `FindDeployLoc` and `_check_goto_cell`: the address of the WalkLine callback is passed on both
    sides.
  - The four grenade callbacks keep their order and their `CZProjectile` calls.
  - `GetRouteFailed`, `GetAiAware`, `SetExtractValve` and `CAiSDeploy::CanPushAiState`: the same
    code with moved fields.
- **`seal_command.cpp` (7 pairs).**
  - `GetCommandName`: the "CMD_..." strings.
  - `GetCommandId`, `IssueCommand`: the same callers.
  - `AllowCommandFOLLOW` and `AllowCommandHOLDPOS`: called in the same order by both
    `AllowCommand`s.
  - `OnCommand`, `AllowCommand`: their vtable slots.
- **`seal_weapon.cpp` (12 pairs).** Confirmed by call places and calls. `WepWaitOn`, `WepWaitOff` and
  `GetAimDot` have the same code with moved fields.
- **Removed rows.** Checked at their call places, and by searching for their constants in SOCOM 2
  (`SetReturnVelocity`, `CanProneAim`).

## Settled pairs

284 rows: 174 pairs, 84 new, 26 removed. The rows that reach outside the list are
explained under "Findings outside these lists":

- 0x2b2ce0 / 0x268320 (`OnActionButton`);
- 0x329df0 / 0x2ef150 (`PushAiState`);
- 0x329e90 / 0x2ef020 and 0x329ea0 / 0x2eed60 (the two `PopAiState`s).

0x329e70 is not repeated here: it was settled new earlier, and this check agrees.

```
release	prototype	basis	checker	date
0x2988f0	0x25efc0	CAiSRescued::~CAiSRescued: the matching slot of the CAiSRescued vtable (SOCOM 2 +0x4c, SOCOM 1 +0x38: slots were added or dropped before it); 1 of 1 calls agree through the map	apache-proto-check-g22	2026-12-14
0x298970	0x25f020	CAiSRescued::CanAttack: the matching slot of the CAiSRescued vtable (SOCOM 2 +0x24, SOCOM 1 +0x20: slots were added or dropped before it)	apache-proto-check-g22	2026-12-14
0x298980	0x25f030	CAiSRescued::CanScan: the matching slot of the CAiSRescued vtable (SOCOM 2 +0x28, SOCOM 1 +0x24: slots were added or dropped before it)	apache-proto-check-g22	2026-12-14
0x298990	0x25f040	CAiSRescued::GetScriptResponse: the matching slot of the CAiSRescued vtable (SOCOM 2 +0x30, SOCOM 1 +0x2c: slots were added or dropped before it)	apache-proto-check-g22	2026-12-14
0x2989b0	new	CAiState default for the new vtable slot +0x14 (8 bytes), in 26 state vtables; SOCOM 1's CAiState vtable has no such slot	apache-proto-check-g22	2026-12-14
0x298a10	0x25f0b0	CAiState::CanCheckStuck: the matching slot of the CAiSAnimate vtable (SOCOM 2 +0x38, SOCOM 1 +0x34: slots were added or dropped before it)	apache-proto-check-g22	2026-12-14
0x298a20	new	CAiState default for the new vtable slot +0x3c, in 25 state vtables	apache-proto-check-g22	2026-12-14
0x298a30	new	CAiState default for the new vtable slot +0x40, in 28 state vtables	apache-proto-check-g22	2026-12-14
0x298a40	new	CAiState default for the new vtable slot +0x44, in 29 state vtables	apache-proto-check-g22	2026-12-14
0x298a50	new	CAiState default for the new vtable slot +0x48, in 29 state vtables	apache-proto-check-g22	2026-12-14
0x298db0	0x25f260	CSealCtrlAi::FindDeployLoc: both pass the WalkLine callback _check_goto_cell (0x2993e0 / 0x25fa70) by address; 6 of 12 calls agree; same place in the file	apache-proto-check-g22	2026-12-14
0x299320	new	map scanline cell test (scanline vector, GetCell and three new map helpers); callers FindDeployLoc, CanDeployAtAction, CheckFollowFireLane, 0x2a5070, 0x30a570, 0x32e5c0	apache-proto-check-g22	2026-12-14
0x2993e0	0x25fa70	_check_goto_cell: the WalkLine callback whose address FindDeployLoc passes on both sides; same place in the file	apache-proto-check-g22	2026-12-14
0x2994d0	0x25fbf0	CSealCtrlAi::CheckStuck: same call place in its only caller; 5 of 11 calls agree; pushes the stuck state through PushAiState (0x329df0) as SOCOM 1 does	apache-proto-check-g22	2026-12-14
0x299d10	0x260070	CAiStuck::Update: at the same call place in 4 of 5 SOCOM 1 call places	apache-proto-check-g22	2026-12-14
0x299de0	0x260160	CAiStuck::UpdateCell: at the same call place in 2 of 2 SOCOM 1 call places; 2 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x299f70	0x260270	CAiStuck::UpdatePos: at the same call place in 1 of 1 SOCOM 1 call places; 2 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x29a000	new	calls CAiStuck::Update and CAiMaps::GetLocation; caller CZSealBody::ProcessQueuedAltitude	apache-proto-check-g22	2026-12-14
0x29a090	0x2602e0	CAiStuck::UpdateSeal: at the same call place in 2 of 2 SOCOM 1 call places; 2 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x29a1f0	0x260410	CAiStuck::Reset: at the same call place in 3 of 3 SOCOM 1 call places	apache-proto-check-g22	2026-12-14
0x29a210	new	clears a small record (byte +8, words +0..+0x20); caller 0x33da50	apache-proto-check-g22	2026-12-14
0x29a240	new	slot +0x98 of the CSealCtrlAi vtable (new): stores a PNT3D at +0x6a0	apache-proto-check-g22	2026-12-14
0x29a260	new	slot +0x94 of the CSealCtrlAi vtable (new): stores a PNT3D at +0x6b8	apache-proto-check-g22	2026-12-14
0x29a280	new	slot +0x90 of the CSealCtrlAi vtable (new): stores a PNT3D at +0x6ac	apache-proto-check-g22	2026-12-14
0x29a2a0	0x260430	CSealCtrlAi::LookAroundTick: at the same call place in 1 of 1 SOCOM 1 call places; 4 of 5 calls agree through the map	apache-proto-check-g22	2026-12-14
0x29a6e0	new	byte computation on a0+8; caller LookAroundTick	apache-proto-check-g22	2026-12-14
0x29a700	new	indexed load from a table at +0x14; caller LookAroundTick	apache-proto-check-g22	2026-12-14
0x29a740	0x2608c0	CSealCtrlAi::OnSeeCorpse: "on_corpse" on both sides; only caller HandleEvent; 8 of 10 calls agree	apache-proto-check-g22	2026-12-14
0x29abe0	0x260df0	CAiSRescued::Tick: slot +0x10 of the CAiSRescued vtable on both sides; 12 of 13 calls agree through the map	apache-proto-check-g22	2026-12-14
0x29af70	0x261180	CAiSRescued::SetExtractValve: the same store of the valve pointer and the same 0x80000000 / bit 0 flag update, at +0x60/+0x2c (were +0x2c/+0x8: CAiState grew); called by CSealUnit::IssueCommand, where SOCOM 1's caller HandleSupport is inlined	apache-proto-check-g22	2026-12-14
0x29afb0	0x2611d0	CAiSRescued::OnSignal: slot +0x8 of the CAiSRescued vtable on both sides; 1 of 1 calls agree through the map	apache-proto-check-g22	2026-12-14
0x29b080	0x261290	CSealCtrlAi::ChooseLookDir: at the same call place in 2 of 8 SOCOM 1 call places; 5 of 5 calls agree through the map	apache-proto-check-g22	2026-12-14
0x29b3a0	0x261490	CAiSPursue::Tick: slot +0x10 of the CAiSPursue vtable on both sides; 47 of 63 calls agree through the map	apache-proto-check-g22	2026-12-14
0x29c200	new	CAiSPursue's entry for the new CAiState slot +0x48: copies +0x58, +0x5c and +0x60 from another state of type 12	apache-proto-check-g22	2026-12-14
0x29c240	0x262630	CAiSPursue::GetStatus: the matching slot of the CAiSPursue vtable (SOCOM 2 +0x18, SOCOM 1 +0x14: slots were added or dropped before it)	apache-proto-check-g22	2026-12-14
0x29c300	0x2626d0	CAiSPursue::OnSignal: slot +0x8 of the CAiSPursue vtable on both sides	apache-proto-check-g22	2026-12-14
0x29c360	0x262720	CAiSAnimate::Tick: slot +0x10 of the CAiSAnimate vtable on both sides; 3 of 3 calls agree through the map	apache-proto-check-g22	2026-12-14
0x29c600	0x2629b0	CAiSAnimate::OnSignal: slot +0x8 of the CAiSAnimate vtable on both sides	apache-proto-check-g22	2026-12-14
0x29c660	0x262a10	CAiSGrenade::Tick: slot +0x10 of the CAiSGrenade vtable on both sides; 27 of 68 calls agree through the map	apache-proto-check-g22	2026-12-14
0x29d750	new	CAiSGrenade's entry for the new CAiState slot +0x14: GetEntityById, then the projectile lookup 0x286d10	apache-proto-check-g22	2026-12-14
0x29d810	0x264250	CAiSGrenade::GrenadeThrowCallback: the four callbacks keep their order; only caller CAiSGrenade::Tick on both sides; the same calls (BuildMTW, SetLaunch, GetNode), plus the new projectile lookup 0x286d10	apache-proto-check-g22	2026-12-14
0x29d970	0x2643a0	CAiSGrenade::GrenadeInHandCallback: the four callbacks keep their order; only caller CAiSGrenade::Tick on both sides; the same calls (BuildMTW, SetPos), plus the new projectile lookup 0x286d10	apache-proto-check-g22	2026-12-14
0x29da20	0x264440	CAiSGrenade::GrenadeGrabCallback: the four callbacks keep their order; only caller CAiSGrenade::Tick on both sides; the same calls (BuildMTW, SetPosStill), plus the new projectile lookup 0x286d10	apache-proto-check-g22	2026-12-14
0x29dad0	0x2644e0	CAiSGrenade::GrenadeReleaseCallback: the four callbacks keep their order; only caller CAiSGrenade::Tick on both sides; the same calls (GetInstance, SetLaunch, GetNode), plus the new projectile lookup 0x286d10	apache-proto-check-g22	2026-12-14
0x29dc00	new	stores an entity id at +0x58 and its projectile (0x286d10) at +0x60	apache-proto-check-g22	2026-12-14
0x29dc30	0x264a70	CAiSGrenade::OnSignal: slot +0x8 of the CAiSGrenade vtable on both sides	apache-proto-check-g22	2026-12-14
0x29dc90	0x264ac0	CAiSDeploy::Tick: slot +0x10 of the CAiSDeploy vtable on both sides; 47 of 55 calls agree through the map	apache-proto-check-g22	2026-12-14
0x29ecc0	0x265b90	CAiSDeploy::CanDeployItem: at the same call place in 2 of 2 SOCOM 1 call places; 4 of 7 calls agree through the map	apache-proto-check-g22	2026-12-14
0x29edc0	0x265c90	CAiSDeploy::OnSignal: slot +0x8 of the CAiSDeploy vtable on both sides; 7 of 7 calls agree through the map	apache-proto-check-g22	2026-12-14
0x29ef80	0x265e00	CAiSDeploy::CanPushAiState: the same body (`slti v0, count, 4`, field +0x34, was +0x10); the matching slot of the CAiSDeploy vtable (SOCOM 2 +0x1c, SOCOM 1 +0x18: slots were added or dropped before it)	apache-proto-check-g22	2026-12-14
0x29ef90	0x265e10	CSealCtrlAi::ComputeThrowFireParams: at the same call place in 2 of 4 SOCOM 1 call places; 7 of 8 calls agree through the map	apache-proto-check-g22	2026-12-14
0x29f310	0x266250	CSealCtrlAi::UpdateThrowFireParams: callers AttackTick and CZKit::TickExplosives on both sides; 6 of 6 calls agree	apache-proto-check-g22	2026-12-14
0x29f450	new	aim-vector helper of 0x29f8f0 (Sub, Normalize)	apache-proto-check-g22	2026-12-14
0x29f530	0x266380	CSealCtrlAi::ComputeProjectileFireParams: the same calls (GetMuzzleVelocity, LeadTargetG, Sub, Normalize twice, _close_enough); now called through the new dispatcher 0x29f8f0, where SOCOM 1's callers CAiSDeploy::Tick and AttackTick called it directly	apache-proto-check-g22	2026-12-14
0x29f8f0	new	fire-parameter dispatcher: ComputeThrowFireParams or ComputeProjectileFireParams, SetTrigger, GetWeaponAccuracy, _saturate; callers CAiSDeploy::Tick and AttackTick, which called the two Compute functions directly in SOCOM 1	apache-proto-check-g22	2026-12-14
0x29fb70	0x266830	AI_FIREPARAMS::setup: at the same call place in 2 of 2 SOCOM 1 call places; 2 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x29fe60	0x266af0	AI_FIREPARAMS::reset: the same stores of the same constants; called by AI_FIREPARAMS::setup	apache-proto-check-g22	2026-12-14
0x29ff60	new	wrapper: GetMapByIndex, CAiMap::FindLookLoc, then FindPeekDir (0x2a0200); called by CAiSPursue::Tick, which made these calls itself in SOCOM 1; the tool's pair with CSealCtrlAi::FindCoverLoc is wrong (that is 0x2a00b0)	apache-proto-check-g22	2026-12-14
0x2a00b0	0x267730	CSealCtrlAi::FindCoverLoc: GetMapByIndex then CAiMap::FindCoverLoc, the same masks (0xfff8003f, 0x7ffff); called by CAiSFlee::Tick at SOCOM 1's call place; the tool paired it with FindPeekDir	apache-proto-check-g22	2026-12-14
0x2a0200	0x2679b0	FindPeekDir(CAiMap*, const CAiMapLoc&, CAiMap::DIR): the same three probes of the direction table (0x5095a0, was 0x449e00) with masks 0xfff8003f and 0xffff0007; dummy_cell replaced by new map helpers; called by the cover and look wrappers 0x2a00b0 and 0x29ff60; the tool left it new	apache-proto-check-g22	2026-12-14
0x2a0650	0x267f60	CSealCtrlAi::PostSoundEvent: same call place in CTSound::Tick; reworked: posts the sound event through CreateAiEvent instead of CAiEvent::Acquire/Create; now also called by CSealCtrl::PlayAiSound	apache-proto-check-g22	2026-12-14
0x2a06d0	0x268000	CSealCtrlAi::PlayAiSound: slot +0x24 of the CSealCtrlAi vtable on both sides; 3 of 5 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a0910	0x268120	CSealCtrlAi::ConfirmAiState: at the same call place in 16 of 17 SOCOM 1 call places; 14 of 15 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a0b10	new	forwards the byte at +0x68c to 0x2a0bf0	apache-proto-check-g22	2026-12-14
0x2a0b20	new	calls 0x2a0b90, then 0x2a0bf0; callers CSealCtrlAi::Tick, InitAiBrain, 0x32a1e0, 0x33e6f0	apache-proto-check-g22	2026-12-14
0x2a0b90	new	looks the body's s16 at +0x12c6 up in a 7-entry table (0x5be200)	apache-proto-check-g22	2026-12-14
0x2a0bf0	new	chooses among GetAnimByType animations with rand, through the accessors 0x2a0e90..0x2a0fe0; callers CTSetAnimSet::Tick, 0x2a0b10, 0x2a0b20	apache-proto-check-g22	2026-12-14
0x2a0e90	new	accessor: returns the s16 at +0x12c6 (`lh`); only caller 0x2a0bf0. The tool's pair with OnActionButton is wrong: that is the empty function 0x2b2ce0 in the same vtable slot	apache-proto-check-g22	2026-12-14
0x2a0ea0	new	rand helper of 0x2a0bf0	apache-proto-check-g22	2026-12-14
0x2a0f10	new	12-byte accessor; only caller 0x2a0bf0	apache-proto-check-g22	2026-12-14
0x2a0f20	new	8-byte accessor; only caller 0x2a0bf0	apache-proto-check-g22	2026-12-14
0x2a0f30	new	8-byte accessor; only caller 0x2a0bf0	apache-proto-check-g22	2026-12-14
0x2a0f40	new	accessor: returns the word at +4 (`lw v0, 4(a0)`); only caller 0x2a0bf0. The tool's pair with PerformCollisionActions is wrong: that slot is gone	apache-proto-check-g22	2026-12-14
0x2a0f50	new	rand helper of 0x2a0bf0	apache-proto-check-g22	2026-12-14
0x2a0fc0	new	20-byte initialiser; callers 0x2a0bf0, 0x33da50 and the CSealCtrlSquirm, CTurret and CTurretDef constructors	apache-proto-check-g22	2026-12-14
0x2a0fe0	new	tests the body's s16 at +0x12c6 against table entries; only caller 0x2a0bf0	apache-proto-check-g22	2026-12-14
0x2a1050	0x268360	CSealCtrlAi::GetAiAware() const: the same loop over the 5-entry awareness table against the float at +0xb4 (was +0xc0); callers CanUseKnife, CTSound::Tick, CAiSScript::Tick/CanPursue, HandleEvent and GetBlipID on both sides	apache-proto-check-g22	2026-12-14
0x2a10b0	0x268400	CSealCtrlAi::AcquireAiAware: at the same call place in 1 of 2 SOCOM 1 call places; 10 of 10 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a14e0	0x268820	CSealCtrlAi::SetAiAware: at the same call place in 7 of 21 SOCOM 1 call places; 2 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a1620	0x268990	CSealCtrlAi::SetAiAware: at the same call place in 3 of 3 SOCOM 1 call places; 2 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a1800	0x268a90	CSealCtrlAi::DoReaction: called by CSealCtrlAi::Tick; after the same rand roll it clears the state stack and pushes AI_STATE 6, 15 and 29, as SOCOM 1's DoReaction does; grew (memset of the reaction, IsTargetValid, FindEnemyNear); the tool left it new	apache-proto-check-g22	2026-12-14
0x2a1df0	new	team change: ftsGetPlayer, 0x2a1f10, SetTeamMask, JoinTeam, CMission::RefreshTeamValves, CSealUnit::Notify; callers CSealCtrlAi::Tick and OnDeath	apache-proto-check-g22	2026-12-14
0x2a1f10	new	called by 0x2a1df0, GetDuckStance, CSealCtrl::PreTick, CSealUnit::Tick and CSealUnit::Notify	apache-proto-check-g22	2026-12-14
0x2a2010	0x268d10	CSealCtrlAi::SetDoReaction: at the same call place in 2 of 2 SOCOM 1 call places	apache-proto-check-g22	2026-12-14
0x2a20f0	0x268dd0	CSealCtrlAi::ActivateEx: at the same call place in 3 of 3 SOCOM 1 call places; 2 of 3 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a2220	0x268ef0	CSealCtrlAi::AnimSignal: only caller CTSignal::Tick on both sides; pushes and pops the state stack at SOCOM 1's PushAiState/PopAiState places (0x329df0, 0x329ea0)	apache-proto-check-g22	2026-12-14
0x2a23d0	new	stores f12 at +0x508	apache-proto-check-g22	2026-12-14
0x2a23e0	0x269140	CSealCtrlAi::SetRoute: at the same call place in 1 of 1 SOCOM 1 call places; 4 of 5 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a2590	0x269260	CSealCtrlAi::SetRoute: at the same call place in 10 of 20 SOCOM 1 call places; 10 of 14 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a2970	new	calls a new CAiPath helper on this+0x45c (0x1c63b0, "dbg_path"), then SetAiMode(3); caller 0x325af0. Not GetDefaultRouteBias, which SOCOM 2 inlines into the two SetRoute overloads	apache-proto-check-g22	2026-12-14
0x2a29c0	0x2696e0	CSealCtrlAi::GetDefaultRouteType: callers the two SetRoute overloads on both sides; 2 of 2 calls agree	apache-proto-check-g22	2026-12-14
0x2a2ad0	0x2697d0	CSealCtrlAi::ClearRoute: at the same call place in 4 of 10 SOCOM 1 call places; 3 of 3 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a2b40	0x269830	CSealCtrlAi::GetRouteFailed: the same test (route state 1..3 gives false, then the route pointer, state 4 and the byte after the state), fields 0x38 further on; only caller CAiSRush::Tick on both sides	apache-proto-check-g22	2026-12-14
0x2a2b90	0x2698a0	CSealCtrlAi::GetRouteComplete: at the same call place in 7 of 11 SOCOM 1 call places	apache-proto-check-g22	2026-12-14
0x2a2bf0	new	faces a map cell (GetCellCenter, GetDirQuat); caller CTGoto::Begin	apache-proto-check-g22	2026-12-14
0x2a2d50	0x269a00	CSealCtrlAi::DoSetStance: at the same call place in 2 of 3 SOCOM 1 call places; 3 of 3 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a3090	new	stance for a state (GetStance, GetStanceFromState); callers 0x2ccd70 and CAiSFollow::OnSignal	apache-proto-check-g22	2026-12-14
0x2a3110	new	random timer (rand); callers CAiSHold::OnSignal, CAiSShotAt::Tick, 0x33a8b0	apache-proto-check-g22	2026-12-14
0x2a31c0	0x269d20	CSealCtrlAi::SetStanceDelayed: at the same call place in 4 of 11 SOCOM 1 call places; 1 of 4 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a3260	0x269eb0	CSealCtrlAi::SetStance: still a wrapper of DoSetStance (now a tail call after storing the stance at +0x281); at the same call place in 10 of 21 SOCOM 1 call places (CTStance::Begin, CTGoto::Begin, CAiSCQBAttack::Tick and others)	apache-proto-check-g22	2026-12-14
0x2a3270	0x269ed0	CSealCtrlAi::SetStanceTimer: at the same call place in 2 of 3 SOCOM 1 call places; 2 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a3360	0x269fd0	CSealCtrlAi::GetDuckStance: GetLeader, Sub, Normalize, GetAiState, GetStance, GetStanceFromState as SOCOM 1 (6 of 6); callers CAiSHold::Tick and CAiSFollow::Tick	apache-proto-check-g22	2026-12-14
0x2a3510	0x26a1a0	CSealCtrlAi::ChooseWeapon: at the same call place in 3 of 3 SOCOM 1 call places; 12 of 13 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a3c40	new	returns the s8 at +0x24	apache-proto-check-g22	2026-12-14
0x2a3c50	new	returns the float at +0x30	apache-proto-check-g22	2026-12-14
0x2a3c60	0x26a770	CSealCtrlAi::FireWhenReady: at the same call place in 4 of 4 SOCOM 1 call places; 4 of 7 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a3e40	0x26a990	CSealCtrlAi::AttackTick: at the same call place in its caller; 39 of 80 calls agree	apache-proto-check-g22	2026-12-14
0x2a4b50	new	timer test: +0x4f8 plus f12 against a constant	apache-proto-check-g22	2026-12-14
0x2a4b80	new	satchel placement ("HACK_SATCHEL", FindDeployLoc, GetRegion, 0x2cb070); callers OnCommand, CAiSBreach::Tick, 0x2a4e70	apache-proto-check-g22	2026-12-14
0x2a4e70	new	explosive choice for AttackTick (0x2a5070, 0x2a4b80)	apache-proto-check-g22	2026-12-14
0x2a5070	new	explosion-radius test (GetWeapon, GetDefaultAmmo, GetExplosionRadius, 0x299320)	apache-proto-check-g22	2026-12-14
0x2a53b0	new	fire-mode change (SetCurFireMode, SetTrigger); callers AttackTick and PreTick	apache-proto-check-g22	2026-12-14
0x2a54a0	0x26bde0	CSealCtrlAi::SetSprayTimer: GetCurItem, SetWeaponState, SetAimDirR as SOCOM 1 (3 of 3); called from the CTParam switch (0x30a570, split out of CTParam::Tick)	apache-proto-check-g22	2026-12-14
0x2a5530	new	AttackTick helper (SetWeaponState, SetGoalDir, SetTrigger, rand)	apache-proto-check-g22	2026-12-14
0x2a56e0	0x26bea0	CSealCtrlAi::SelectFireParams: at the same call place in 2 of 2 SOCOM 1 call places; 21 of 21 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a5ea0	0x26c600	CSealCtrlAi::SetTarget: the matching slot of the CSealCtrlAi vtable (SOCOM 2 +0xb0, SOCOM 1 +0xa0: slots were added or dropped before it); 4 of 4 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a61b0	0x26c8e0	CSealCtrl::SlideTick: the matching slot of the CRemoteCtrl vtable (SOCOM 2 +0x8c, SOCOM 1 +0x90: slots were added or dropped before it); at the same call place in 1 of 1 SOCOM 1 call places; 5 of 6 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a6580	0x26cca0	CSealCtrlAi::SlideTick: the matching slot of the CSealCtrlAi vtable (SOCOM 2 +0x8c, SOCOM 1 +0x90: slots were added or dropped before it); 2 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a6650	0x26cd00	CSealCtrl::CreepTick: the matching slot of the CRemoteCtrl vtable (SOCOM 2 +0x88, SOCOM 1 +0x8c: slots were added or dropped before it); at the same call place in 1 of 1 SOCOM 1 call places; 6 of 9 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a6eb0	0x26d440	CSealCtrlAi::IdleTick: at the same call place in 1 of 1 SOCOM 1 call places; 5 of 5 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a7040	0x26d590	CSealCtrlAi::AllStop: at the same call place in 3 of 6 SOCOM 1 call places	apache-proto-check-g22	2026-12-14
0x2a70f0	0x26d620	CSealCtrlAi::SetThrottle: slot +0x20 of the CSealCtrlAi vtable on both sides; reduced to the store of f12 at +0x254 + 4*index	apache-proto-check-g22	2026-12-14
0x2a7100	0x26d680	CSealCtrlAi::PathFollowTick: at the same call place in 1 of 2 SOCOM 1 call places; 33 of 52 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2a8940	new	rand-based helper of PathFollowTick	apache-proto-check-g22	2026-12-14
0x2a8b20	0x26eb20	FindSealAtLoc: at the same call place in 2 of 2 SOCOM 1 call places	apache-proto-check-g22	2026-12-14
0x2a8cd0	new	FindSealInRange wrapper (range taken from +0xc4)	apache-proto-check-g22	2026-12-14
0x2b2ce0	0x268320	CSealCtrlAi::OnActionButton: empty void function (`jr ra; nop`) in slot +0x78 of the CSealCtrlAi vtable, as SOCOM 1's; the tool paired it with GetJumpFlag (which returns 0 and was SOCOM 1's last slot, +0xa4)	apache-proto-check-g22	2026-12-14
0x2c9c80	0x28e700	CSealCtrl::GetCommandId: GetCommandName and strcasecmp; callers CMission::Read, InitMultiplayerMessages and CTComm::Parse on both sides	apache-proto-check-g22	2026-12-14
0x2c9d00	new	item display names ("Frag grenade", "Flashbang", "Claymore", ...) through 0x2ca000; callers 0x4f0f90, 0x4f1160	apache-proto-check-g22	2026-12-14
0x2c9fa0	new	"CROSS HAIRS" through 0x2ca000; callers 0x4f0f90, 0x4f1160	apache-proto-check-g22	2026-12-14
0x2ca000	new	item and target code names ("FRAG", "BANG", "CROSSHAIRS", "CHARLIE", ...)	apache-proto-check-g22	2026-12-14
0x2ca2b0	new	command help texts ("Take all available shots and move to . . .", "Follow me", ...)	apache-proto-check-g22	2026-12-14
0x2ca450	new	"RE GROUP" through 0x2ca4a0	apache-proto-check-g22	2026-12-14
0x2ca4a0	new	command display names ("ATTACK TO", "BREACH", "HOLD POSITION", ...), falling back on GetCommandName	apache-proto-check-g22	2026-12-14
0x2ca640	new	parses the code names back ("null", "BR_BANG", "CHARLIE", ...)	apache-proto-check-g22	2026-12-14
0x2ca8d0	new	multiplayer message names ("CMD_MP_GRENADE_THROWN", ...); caller 0x2c9c00	apache-proto-check-g22	2026-12-14
0x2caaf0	0x28e770	CSealCtrl::GetCommandName: the "CMD_..." name switch ("CMD_UNKNOWN", "CMD_ACTION", ...), more commands now; called by GetCommandId on both sides	apache-proto-check-g22	2026-12-14
0x2cacf0	new	map location of a team letter ("charlie" .. "zulu") through CAiMaps::GetLocation	apache-proto-check-g22	2026-12-14
0x2cae80	new	command helper of OnCommand and AllowCommand (table at 0x520af0)	apache-proto-check-g22	2026-12-14
0x2caf40	new	reticule target location (GetReticuleDi, GetLocation, WalkLine with 0x2cb0e0, 0x2cacf0); caller CSealUnit::IssueCommand	apache-proto-check-g22	2026-12-14
0x2cb070	new	WalkLine with the callback 0x2cb0e0; callers 0x2a4b80, 0x33dfa0	apache-proto-check-g22	2026-12-14
0x2cb0e0	new	WalkLine cell callback (its address is passed by 0x2caf40 and 0x2cb070)	apache-proto-check-g22	2026-12-14
0x2cb150	0x28c8f0	CSealCtrlAi::OnCommand: the matching slot of the CSealCtrlAi vtable (SOCOM 2 +0x84, SOCOM 1 +0x88: slots were added or dropped before it); 24 of 68 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2cc130	0x28dfd0	CZSealBody::IssueCommand: callers AiOrdersPacketHandler, CSealUnit::Tick and CSealUnit::IssueCommand on both sides	apache-proto-check-g22	2026-12-14
0x2cc230	0x28e0c0	CSealCtrlAi::AllowCommand: slot +0x28 of the CSealCtrlAi vtable on both sides; 14 of 24 calls agree through the map	apache-proto-check-g22	2026-12-14
0x2cc810	new	AllowCommand helper (CanPushAiState, GetActionById, 0x2cc9a0)	apache-proto-check-g22	2026-12-14
0x2cc9a0	new	closest action at the reticule (GetReticuleAction, CNodeAction::GetClosestAction); callers OnCommand, 0x2cc810	apache-proto-check-g22	2026-12-14
0x2ccb90	new	pull-out check ("on_pullout"); caller AllowCommand	apache-proto-check-g22	2026-12-14
0x2ccd70	new	AllowCommand helper calling AllowCommandHOLDPOS and 0x2a3090	apache-proto-check-g22	2026-12-14
0x2ccfd0	0x28eac0	CSealCtrl::AllowCommandHOLDPOS: CRemoteCtrl::AllowCommand calls FOLLOW then HOLDPOS on both sides, and CSealCtrlAi::AllowCommand calls it after FOLLOW on both	apache-proto-check-g22	2026-12-14
0x2cd2d0	0x28ed80	CSealCtrl::AllowCommandFOLLOW: CRemoteCtrl::AllowCommand calls FOLLOW then HOLDPOS on both sides, and CSealCtrlAi::AllowCommand calls it before HOLDPOS on both	apache-proto-check-g22	2026-12-14
0x2cd630	new	helper of AllowCommand, AllowCommandHOLDPOS, AllowCommandFOLLOW and 0x2ccb90 (GetAiState, GetReticuleSeal)	apache-proto-check-g22	2026-12-14
0x2cd830	new	swaps controller mappings 3 and 12 (0x23d5d0/0x23d5f0); callers UIStoreOptions and CZPauseTest::HandleSelectionInput	apache-proto-check-g22	2026-12-14
0x304080	0x2c5870	CTWait::Tick: registered as the ai::WAIT tick callback by RegisterCommands on both sides; 1 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x304250	0x2c5a70	CTWait::Begin: registered as the ai::WAIT begin callback by RegisterCommands on both sides; 1 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x304500	0x2c5c90	CTValve::Tick: registered as the ai::VALVE tick callback by RegisterCommands on both sides; 2 of 3 calls agree through the map	apache-proto-check-g22	2026-12-14
0x304660	0x2c5d50	CTValve::Parse: registered as the ai::VALVE parse callback by RegisterCommands on both sides; 7 of 7 calls agree through the map	apache-proto-check-g22	2026-12-14
0x304b20	new	`ai::TURRET` tick callback (registered by RegisterCommands); SOCOM 1 has no TURRET command	apache-proto-check-g22	2026-12-14
0x304da0	new	`ai::TURRET` parse callback	apache-proto-check-g22	2026-12-14
0x304f10	0x2c6230	CTTeam::Tick: registered as the ai::TEAM tick callback by RegisterCommands on both sides; 6 of 7 calls agree through the map	apache-proto-check-g22	2026-12-14
0x305110	0x2c6390	CTTeam::Parse: registered as the ai::TEAM parse callback by RegisterCommands on both sides; 5 of 5 calls agree through the map	apache-proto-check-g22	2026-12-14
0x305230	0x2c64a0	CTRegion::Tick: registered as the ai::INREGION tick callback by RegisterCommands on both sides; 7 of 12 calls agree through the map	apache-proto-check-g22	2026-12-14
0x305720	0x2c6ab0	CTRegion::Parse: registered as the ai::INREGION parse callback by RegisterCommands on both sides; 6 of 9 calls agree through the map	apache-proto-check-g22	2026-12-14
0x305910	0x2c6c40	CTRange::Tick: registered as the ai::INRANGE tick callback by RegisterCommands on both sides; 3 of 6 calls agree through the map	apache-proto-check-g22	2026-12-14
0x305b40	0x2c6df0	CTRange::Parse: registered as the ai::INRANGE parse callback by RegisterCommands on both sides; 3 of 5 calls agree through the map	apache-proto-check-g22	2026-12-14
0x305c50	0x2c6f20	CTStopAll::Tick: registered as the ai::STOPALL tick callback by RegisterCommands on both sides; 1 of 1 calls agree through the map	apache-proto-check-g22	2026-12-14
0x305d90	0x2c7040	CTState::Tick: registered as the ai::STATE tick callback by RegisterCommands on both sides; 10 of 13 calls agree through the map	apache-proto-check-g22	2026-12-14
0x306510	0x2c7470	CTState::Parse: registered as the ai::STATE parse callback by RegisterCommands on both sides; 11 of 11 calls agree through the map	apache-proto-check-g22	2026-12-14
0x306a70	0x2c7690	CTStance::Tick: registered as the ai::STANCE tick callback by RegisterCommands on both sides	apache-proto-check-g22	2026-12-14
0x306be0	0x2c7760	CTStance::End: registered as the ai::STANCE end callback by RegisterCommands on both sides; 1 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x306d30	0x2c7820	CTStance::Begin: registered as the ai::STANCE begin callback by RegisterCommands on both sides; 2 of 3 calls agree through the map	apache-proto-check-g22	2026-12-14
0x306e80	0x2c78e0	CTStance::Parse: registered as the ai::STANCE parse callback by RegisterCommands on both sides; 8 of 8 calls agree through the map	apache-proto-check-g22	2026-12-14
0x306fd0	0x2c7d20	CTSound::Tick: registered as the ai::SOUND tick callback by RegisterCommands on both sides; 8 of 10 calls agree through the map	apache-proto-check-g22	2026-12-14
0x307480	0x2c8180	CTSound::Parse: registered as the ai::SOUND parse callback by RegisterCommands on both sides; 15 of 15 calls agree through the map	apache-proto-check-g22	2026-12-14
0x3078e0	0x2c8630	CTSignal::Tick: registered as the ai::SIGNAL tick callback by RegisterCommands on both sides; 2 of 3 calls agree through the map	apache-proto-check-g22	2026-12-14
0x307cb0	0x2c8740	CTSignal::Parse: registered as the ai::SIGNAL parse callback by RegisterCommands on both sides; 4 of 5 calls agree through the map	apache-proto-check-g22	2026-12-14
0x307f40	0x2c8a40	CTSetAnimSet::Tick: registered as the ai::SETANIMSET tick callback by RegisterCommands on both sides; 1 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x308380	0x2c8b20	CTSetAnimSet::Parse: registered as the ai::SETANIMSET parse callback by RegisterCommands on both sides; 2 of 5 calls agree through the map	apache-proto-check-g22	2026-12-14
0x3084e0	0x2c8c40	CTSetMode::Tick: registered as the ai::SETMODE tick callback by RegisterCommands on both sides; 2 of 4 calls agree through the map	apache-proto-check-g22	2026-12-14
0x308690	0x2c8dc0	CTSetMode::Parse: registered as the ai::SETMODE parse callback by RegisterCommands on both sides; 5 of 5 calls agree through the map	apache-proto-check-g22	2026-12-14
0x308910	0x2c9060	CTSelect::Parse: registered as the ai::SELECT parse callback by RegisterCommands on both sides; 2 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x308b20	0x2c9520	CTPlay::End: registered as the ai::ANIMATE end callback by RegisterCommands on both sides	apache-proto-check-g22	2026-12-14
0x308ef0	0x2c91f0	CTPlay::Tick: registered as the ai::ANIMATE tick callback by RegisterCommands on both sides; 11 of 14 calls agree through the map	apache-proto-check-g22	2026-12-14
0x309630	0x2c95f0	CTPlay::Begin: registered as the ai::ANIMATE begin callback by RegisterCommands on both sides; 2 of 3 calls agree through the map	apache-proto-check-g22	2026-12-14
0x309ab0	0x2c9770	CTPlay::Parse: registered as the ai::ANIMATE parse callback by RegisterCommands on both sides; 9 of 9 calls agree through the map	apache-proto-check-g22	2026-12-14
0x309d30	0x2c99e0	CTPlay::Create: at the same call place in its only caller; 1 of 1 calls agree	apache-proto-check-g22	2026-12-14
0x309ec0	0x2c9b90	CTPursue::End: registered as the ai::PURSUE end callback by RegisterCommands on both sides	apache-proto-check-g22	2026-12-14
0x309fd0	0x2c9c10	CTPursue::Tick: registered as the ai::PURSUE tick callback by RegisterCommands on both sides	apache-proto-check-g22	2026-12-14
0x30a140	0x2c9cc0	CTPursue::Begin: registered as the ai::PURSUE begin callback by RegisterCommands on both sides; 2 of 3 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30a350	0x2c9e40	CTParam::Tick: registered as the ai::PARAM tick callback by RegisterCommands on both sides; 2 of 20 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30a570	new	the parameter switch of CTParam::Tick, split out (the setters SetStanceDelayed, SetAiAware, SetSleeping, SetSprayTimer, SetViewRange, SetHealth, GetAiAware and the compares 0x313ed0/0x313f90); the tool's pair with taskParamCompare is wrong (that is 0x313f90)	apache-proto-check-g22	2026-12-14
0x30ad50	0x2cab70	CTParam::Parse: registered as the ai::PARAM parse callback by RegisterCommands on both sides; 5 of 7 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30b3d0	0x2cb090	CTPaint::Parse: registered as the ai::PAINT parse callback by RegisterCommands on both sides; 8 of 8 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30b630	0x2cb2f0	CTMove::End: registered as the ai::MOVE end callback by RegisterCommands on both sides	apache-proto-check-g22	2026-12-14
0x30b750	0x2cb390	CTMove::Tick: registered as the ai::MOVE tick callback by RegisterCommands on both sides	apache-proto-check-g22	2026-12-14
0x30b880	0x2cb450	CTMove::Begin: registered as the ai::MOVE begin callback by RegisterCommands on both sides; 14 of 17 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30c2b0	0x2cbe90	CTMap::Tick: registered as the ai::MAP tick callback by RegisterCommands on both sides; 7 of 8 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30c530	0x2cc020	CTMap::Parse: registered as the ai::MAP parse callback by RegisterCommands on both sides; 8 of 8 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30c910	0x2cc1b0	CTMacro::Tick: registered as the ai::MACRO tick callback by RegisterCommands on both sides; 4 of 5 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30cb90	0x2cc360	CTMacro::Begin: registered as the ai::MACRO begin callback by RegisterCommands on both sides; 1 of 3 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30cde0	new	`ai::LOOKAT` end callback; SOCOM 1 registers LOOKAT without one	apache-proto-check-g22	2026-12-14
0x30cf20	0x2cc570	CTLookAt::Tick: registered as the ai::LOOKAT tick callback by RegisterCommands on both sides; 2 of 13 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30d1a0	0x2cc820	CTLookAt::Begin: registered as the ai::LOOKAT begin callback by RegisterCommands on both sides; 1 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30d4e0	0x2cc930	CTLookAt::Parse: registered as the ai::LOOKAT parse callback by RegisterCommands on both sides; 14 of 21 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30d960	new	name-list helper of CTLookAt::Parse (strlen, calloc, AddName)	apache-proto-check-g22	2026-12-14
0x30dac0	0x2ccdf0	CTInView::Tick: registered as the ai::INVIEW tick callback by RegisterCommands on both sides; 4 of 6 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30e090	0x2ccfb0	CTInView::Parse: registered as the ai::INVIEW parse callback by RegisterCommands on both sides; 7 of 12 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30e240	0x2cd170	CTInState::Tick: registered as the ai::INSTATE tick callback by RegisterCommands on both sides; 2 of 4 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30e540	0x2cd330	CTInState::Parse: registered as the ai::INSTATE parse callback by RegisterCommands on both sides; 5 of 7 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30e690	0x2cd4a0	get_state_fixup(const char*): at the same call place in CTState::Parse; 9 of 9 calls agree	apache-proto-check-g22	2026-12-14
0x30e7f0	0x2cd5d0	CTHold::End: registered as the ai::HOLD end callback by RegisterCommands on both sides	apache-proto-check-g22	2026-12-14
0x30e930	0x2cd680	CTHold::Tick: registered as the ai::HOLD tick callback by RegisterCommands on both sides	apache-proto-check-g22	2026-12-14
0x30eab0	0x2cd760	CTHold::Begin: registered as the ai::HOLD begin callback by RegisterCommands on both sides; 2 of 3 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30ec40	0x2cd860	CTHold::Parse: registered as the ai::HOLD parse callback by RegisterCommands on both sides; 3 of 3 calls agree through the map	apache-proto-check-g22	2026-12-14
0x30ee00	new	`ai::GROUP` end callback (new command)	apache-proto-check-g22	2026-12-14
0x30ef10	new	`ai::GROUP` tick callback	apache-proto-check-g22	2026-12-14
0x30f040	new	`ai::GROUP` begin callback	apache-proto-check-g22	2026-12-14
0x30f620	new	`ai::GROUP` parse callback	apache-proto-check-g22	2026-12-14
0x3106c0	new	helper of the GROUP parse 0x30f620	apache-proto-check-g22	2026-12-14
0x310ac0	0x2cd930	CTGoto::End: registered as the ai::GOTO end callback by RegisterCommands on both sides	apache-proto-check-g22	2026-12-14
0x310c30	0x2cda20	CTGoto::Tick: registered as the ai::GOTO tick callback by RegisterCommands on both sides; 2 of 3 calls agree through the map	apache-proto-check-g22	2026-12-14
0x310dd0	0x2cdb30	CTGoto::Begin: registered as the ai::GOTO begin callback by RegisterCommands on both sides; 14 of 17 calls agree through the map	apache-proto-check-g22	2026-12-14
0x3114e0	0x2ce110	CTGoto::Parse: registered as the ai::GOTO parse callback by RegisterCommands on both sides; 13 of 14 calls agree through the map	apache-proto-check-g22	2026-12-14
0x311930	0x2ce570	CTFireWeapon::Tick: registered as the ai::FIREWEAPON tick callback by RegisterCommands on both sides; 4 of 5 calls agree through the map	apache-proto-check-g22	2026-12-14
0x311c20	0x2ce7a0	CTFireWeapon::Begin: registered as the ai::FIREWEAPON begin callback by RegisterCommands on both sides; 1 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x311e10	0x2ce900	CTFireMode::Tick: registered as the ai::FIREMODE tick callback by RegisterCommands on both sides	apache-proto-check-g22	2026-12-14
0x311f40	0x2ce9a0	CTFireMode::Begin: registered as the ai::FIREMODE begin callback by RegisterCommands on both sides; 3 of 4 calls agree through the map	apache-proto-check-g22	2026-12-14
0x3123d0	0x2ced80	CTEvent::Tick: registered as the ai::EVENT tick callback by RegisterCommands on both sides; 5 of 6 calls agree through the map	apache-proto-check-g22	2026-12-14
0x312810	0x2cf200	the End callback of SOCOM 1's `ai::DOOR` (CTDoor::End), the same body apart from the inlined taskFindParam, in the same place of the file and of RegisterCommands; but SOCOM 2 registers it as `ai::DRAIN` (class name CTDrain is a guess), so SOCOM 1's name is not carried over	apache-proto-check-g22	2026-12-14
0x312930	0x2cf270	the Tick callback of SOCOM 1's `ai::DOOR` (CTDoor::Tick), the same body apart from the inlined taskFindParam; registered as `ai::DRAIN` in SOCOM 2 (class name CTDrain is a guess)	apache-proto-check-g22	2026-12-14
0x312a60	new	`ai::DRAIN` begin callback, much like its end; SOCOM 1's DOOR begin is a different body	apache-proto-check-g22	2026-12-14
0x312b80	new	`ai::DRAIN` parse callback (returns 0)	apache-proto-check-g22	2026-12-14
0x312b90	0x2cf350	CTDebug::Tick: registered as the ai::DEBUG tick callback by RegisterCommands on both sides	apache-proto-check-g22	2026-12-14
0x312d30	0x2cf460	CTDebug::Parse: registered as the ai::DEBUG parse callback by RegisterCommands on both sides; 3 of 3 calls agree through the map	apache-proto-check-g22	2026-12-14
0x312f00	new	`ai::CREATE` tick callback (new command)	apache-proto-check-g22	2026-12-14
0x313120	new	`ai::CREATE` parse callback	apache-proto-check-g22	2026-12-14
0x3131e0	0x2cf5d0	CTComm::Tick: registered as the ai::COMM tick callback by RegisterCommands on both sides; 2 of 11 calls agree through the map	apache-proto-check-g22	2026-12-14
0x313490	0x2cf9c0	CTComm::Parse: registered as the ai::COMM parse callback by RegisterCommands on both sides; 3 of 4 calls agree through the map	apache-proto-check-g22	2026-12-14
0x313570	0x2cfdc0	CSealCtrlAi::RegisterCommands: 33 of 33 CZAnimMain::AddCmd registrations of the shared commands agree slot by slot	apache-proto-check-g22	2026-12-14
0x313d60	0x2cae40	get_param(const char*): at the same call place in its only caller; the parameter-name table it searches is the CTParam table	apache-proto-check-g22	2026-12-14
0x313ed0	new	int counterpart of taskParamCompare (the same 7-way switch, integer compares by reference); caller 0x30a570	apache-proto-check-g22	2026-12-14
0x313f90	0x2caa90	taskParamCompare (float): the same 7-way switch on the compare op with the same float compares in the same order; the values now come by reference; called by 0x30a570; the tool left it new	apache-proto-check-g22	2026-12-14
0x314090	0x2d0570	CZSealBody::CanAttainAim: at the same call place in 1 of 1 SOCOM 1 call places; 7 of 7 calls agree through the map	apache-proto-check-g22	2026-12-14
0x314370	0x2d07b0	CZSealBody::GetAimDot: the same dot product of the two aim vectors at +0x13c0/+0x13cc (were +0x10e0/+0x10ec); called by CZKit::HandleFireWeapon on both sides	apache-proto-check-g22	2026-12-14
0x3143a0	0x2d0910	CZSealBody::UpdateAimDir: at the same call place in 2 of 2 SOCOM 1 call places; 18 of 24 calls agree through the map	apache-proto-check-g22	2026-12-14
0x314a10	0x2d0f20	CZSealBody::UpdateAimParams: at the same call place in 2 of 2 SOCOM 1 call places; 2 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x314aa0	0x2d1080	CZSealBody::SetAimPointW: at the same call place in 4 of 6 SOCOM 1 call places; 2 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x314bc0	0x2d11a0	CZSealBody::CalcAimGoal: at the same call place in 4 of 5 SOCOM 1 call places; 2 of 2 calls agree through the map	apache-proto-check-g22	2026-12-14
0x314ef0	0x2d14b0	CZSealBody::GetNodePos: callers CheckDIShoot and UpdateAimParams on both sides; PartInSpace as SOCOM 1; GetCurItemType + BodyWepPart replaced by 0x2f0eb0	apache-proto-check-g22	2026-12-14
0x315130	0x2d1720	CZSealBody::GetFirepointPos: at the same call place in 5 of 7 SOCOM 1 call places; 1 of 1 calls agree through the map	apache-proto-check-g22	2026-12-14
0x315240	0x2d18a0	CZSealBody::WeaponsTick: at the same call place in 1 of 1 SOCOM 1 call places; 10 of 10 calls agree through the map	apache-proto-check-g22	2026-12-14
0x3153f0	0x2d1a70	CZSealBody::SetWeaponState: at the same call place in 20 of 27 SOCOM 1 call places; 5 of 5 calls agree through the map	apache-proto-check-g22	2026-12-14
0x315570	0x2d1c00	CZSealBody::WepWaitOn: the same four constants (0.1, 100000.0, 0.5, ...) into the same four fields (+0xee8.., were +0xdf4..); callers CZSealBody's constructor, SetCurItemByIndex and SetCurItemEnum on both sides	apache-proto-check-g22	2026-12-14
0x3155a0	0x2d1c30	CZSealBody::WepWaitOff: zeroes the four WepWaitOn fields (+0xee8..+0xef4, were +0xdf4..+0xe00); callers SetCurItemByIndex and SetCurItemEnum on both sides	apache-proto-check-g22	2026-12-14
0x329df0	0x2ef150	CSealCtrlAi::PushAiState(AI_STATE, bool): CanPushAiState, then forwards (this+0x40c, this, state, flag) to the state stack (0x32bea0), the twin of SetAiState 0x329d90; at SOCOM 1's PushAiState call places in OnSeeCorpse, CAiSRescued::Tick, CAiSGrenade::Tick, ActivateEx, AttackTick, PathFollowTick, SetSnoozing, OnStunDamage, AcquireRemoteAi and others; DoReaction pushes 6, 15, 29 through it. Not taskFindParam, which is inlined	apache-proto-check-g22	2026-12-14
0x329e50	new	forwards (this+0x40c, this, a1, a2) to the state stack (0x32ba10); only caller StateTick	apache-proto-check-g22	2026-12-14
0x329e90	0x2ef020	CSealCtrlAi::PopAiState(): forwards (this+0x40c, this) to the stack pop 0x32bc10; called by CAiSEvent::Tick (SOCOM 1's only caller) and CTState::Tick; the pairing rests on the caller and the argument shape (a guess)	apache-proto-check-g22	2026-12-14
0x329ea0	0x2eed60	CSealCtrlAi::PopAiState(AI_STATE): forwards (this+0x40c, this, state) to the state stack (0x32b960); at SOCOM 1's call places in AnimSignal, SetSnoozing and SetAiEnabled (3 of 3)	apache-proto-check-g22	2026-12-14
removed	0x25f0c0	CSealCtrlAi::PushEventState: OnWeaponHit, its only caller, no longer calls a copy of it (0x33fb10, a forwarder in another module, sits at its place)	apache-proto-check-g22	2026-12-14
removed	0x260860	CAiRange::Init: no SOCOM 2 call at any of its places (LookAroundTick, PreTick, PostTick, the static initialiser)	apache-proto-check-g22	2026-12-14
removed	0x2629a0	CAiSAnimate::GetSelf (`return this`): inlined; CAiSAnimate::Tick and CAiSGrenade::Tick call nothing there	apache-proto-check-g22	2026-12-14
removed	0x264240	CAiSGrenade::GetSelf (`return this`): inlined	apache-proto-check-g22	2026-12-14
removed	0x264600	CSealCtrlAi::SetReturnVelocity: its constants (0x3f12d57c, 0xbf51b3d0) are nowhere in SOCOM 2; CAiSGrenade::Tick calls nothing like it	apache-proto-check-g22	2026-12-14
removed	0x2667f0	is_throwtype(EQUIP_ITEM): inlined into AI_FIREPARAMS::setup	apache-proto-check-g22	2026-12-14
removed	0x268350	CSealCtrlAi::PerformCollisionActions (`return 0`): its vtable slot (+0x7c) is gone; SOCOM 2's +0x7c holds PerformReticleActions	apache-proto-check-g22	2026-12-14
removed	0x2683b0	CSealCtrlAi::GetAiAware(float): no SOCOM 2 copy; the const overload 0x2a1050 holds the same loop	apache-proto-check-g22	2026-12-14
removed	0x269080	CSealCtrlAi::SetHoldFire: inlined or dropped; four of its five call places hold no call in SOCOM 2	apache-proto-check-g22	2026-12-14
removed	0x269630	CSealCtrlAi::GetDefaultRouteBias: inlined into the two SetRoute overloads (its two GetAiState calls sit at its call places)	apache-proto-check-g22	2026-12-14
removed	0x26be50	CSealCtrlAi::CanAttack(CEntity*): no call at its places in SetTarget and HandleEvent	apache-proto-check-g22	2026-12-14
removed	0x26c580	CSealCtrlAi::SetValve: no SOCOM 2 copy; HandleEvent's call place holds other calls	apache-proto-check-g22	2026-12-14
removed	0x26eaf0	allocator<CAiPath::point>::destroy: inlined (PathFollowTick and SetAiMode call no small helper)	apache-proto-check-g22	2026-12-14
removed	0x26eb00	vector<CAiPath::point>::back: inlined	apache-proto-check-g22	2026-12-14
removed	0x2c59d0	taskFindParam(unsigned, int): inlined at every call place (the GetCmd loop sits in the task bodies); the tool's partner 0x329df0 is PushAiState	apache-proto-check-g22	2026-12-14
removed	0x2c7a20	CTSpecial::Tick: `ai::SPECIAL` is not registered in SOCOM 2	apache-proto-check-g22	2026-12-14
removed	0x2c7ba0	CTSpecial::End: `ai::SPECIAL` is not registered in SOCOM 2	apache-proto-check-g22	2026-12-14
removed	0x2c7c70	CTSpecial::Begin: `ai::SPECIAL` is not registered in SOCOM 2	apache-proto-check-g22	2026-12-14
removed	0x2c7cc0	CTSpecial::Parse: `ai::SPECIAL` is not registered in SOCOM 2	apache-proto-check-g22	2026-12-14
removed	0x2c8940	CTSignal::GetSignalByName: inlined into CTSignal::Parse 0x307cb0	apache-proto-check-g22	2026-12-14
removed	0x2cb260	CAiMap::region::GetTypeName: inlined into CTPaint::Parse and CTMap::Parse	apache-proto-check-g22	2026-12-14
removed	0x2cf330	CTDoor::Begin: `ai::DOOR` is gone; DRAIN's begin 0x312a60 is a different body	apache-proto-check-g22	2026-12-14
removed	0x2cf340	CTDoor::Parse: `ai::DOOR` is gone; DRAIN's parse 0x312b80 only returns 0	apache-proto-check-g22	2026-12-14
removed	0x2cfa80	CTAction::Tick: `ai::ACTION` is not registered in SOCOM 2	apache-proto-check-g22	2026-12-14
removed	0x2cfcb0	CTAction::Parse: `ai::ACTION` is not registered in SOCOM 2	apache-proto-check-g22	2026-12-14
removed	0x2d07e0	CZSealBody::CanProneAim: its constants (0x3ed81062, 0xbed81062) are nowhere in SOCOM 2; its places in Prone, SetStance, InStateProne and CanProneAimNow hold no call	apache-proto-check-g22	2026-12-14
```

## New and removed

- **New: 84.**
  - The `CAiState` defaults and overrides for the new slots.
  - The new `CSealCtrlAi` slots (0x29a240, 0x29a260, 0x29a280).
  - The `seal_ai.cpp` helpers named in the block.
  - The command UI code of `seal_command.cpp`.
  - The task callbacks of TURRET, GROUP, CREATE and DRAIN (Begin and Parse), and LOOKAT's End.
  - The split-out `CTParam` switch and the int compare.
  - The forwarder 0x329e50.
  - The five rows whose tool pair was wrong (0x29ff60, 0x2a0e90, 0x2a0f40, 0x2a2970, 0x30a570).
- **Removed: 26.**
  - SPECIAL (4) and ACTION (2) callbacks; DOOR's Begin and Parse.
  - Inlined helpers: `taskFindParam`, `GetSignalByName`, `GetTypeName`, both `GetSelf`s,
    `is_throwtype`, `GetDefaultRouteBias`, and the two `CAiPath::point` vector helpers.
  - Dropped code: `PerformCollisionActions`, `PushEventState`, `CAiRange::Init`,
    `SetReturnVelocity`, `GetAiAware(float)`, `SetHoldFire`, `CanAttack(CEntity*)`, `SetValve`,
    `CanProneAim`.

## Still unsure

- **DOOR or DRAIN.** 0x312810 and 0x312930 are SOCOM 1's `CTDoor::End` and `CTDoor::Tick` by
  body, place and slot, but SOCOM 2 registers them under `ai::DRAIN`. The block pairs them without
  carrying the name. Should the class be `CTDrain` (a guess) or keep `CTDoor`?
- **0x329e90 = `PopAiState()`** rests on one shared caller (`CAiSEvent::Tick`) and the argument
  shape; it is marked as a guess in the block.
- **Unowned blocks.** None of them has a file-name string.
  - 0x298a20..0x298a50: `CAiState` defaults among the other `CAiState` copies in `seal_ai.cpp`.
    They belong there.
  - 0x2cd630: a helper of the `AllowCommand` family. It belongs in `seal_command.cpp`.
  - 0x313ed0, 0x313f90: the compare templates. Their only caller is in `seal_tasks.cpp`, and
    0x313f90 is SOCOM 1's `taskParamCompare` of that file. They belong in `seal_tasks.cpp`.
  - 0x329e50..0x329ea0: the state-stack forwarders. They belong in `seal_aistate.cpp`, together
    with 0x329df0. Their neighbours `SetAiState` (0x329d90) and `CanPushAiState` (0x329ec0) are in
    that file, and SOCOM 1's `PushAiState` and `PopAiState` are too. The owner range
    0x329df0-0x329ea0 was given to `seal_tasks.cpp` only because of the wrong `taskFindParam`
    pair.
  - 0x2cd830 swaps controller mappings 3 and 12. Its callers are UI code. It lies between
    `seal_command.cpp`'s last function and `seal_ctrl.cpp`'s `MPBomb_TimerAvailable` (0x2cd880).
    Nothing decides between the end of `seal_command.cpp` and the start of `seal_ctrl.cpp`. In
    SOCOM 1, `seal_ctrl.cpp` starts with `CSealCtrl::MenuStateIs`, which SOCOM 2 dropped. Left
    unplaced.

## Conflicts

None with `settled-pairs.tsv`. One doubt, not settled here:

- **0x329e70.** It was settled new earlier. It may be SOCOM 1's `PopToAiState(AI_STATE)`
  (0x2eeeb0):
  - both are called by `OnCommand`;
  - SOCOM 2's `DoReaction` calls it with (1, 0) where SOCOM 1's called `ClearAiState(1)`.

  This is not proven.

## Findings outside these lists

- **`seal_aistate.cpp` rows.** SOCOM 1's `PushAiState` (0x2ef150) is 0x329df0, not 0x298a60, and
  this note settles it.
  - 0x298a60 is new. It pushes AI_STATE 17, and sits at `PushAiState`'s place in `InitAiBrain`
    and `RestrainBuddy`.
  - SOCOM 1's `PopAiState(AI_STATE)` (0x2eed60) and `PopAiState()` (0x2ef020), listed as
    removed, are 0x329ea0 and 0x329e90 (settled here).
- **0x2b2ce0 is `CSealCtrlAi::OnActionButton`** (SOCOM 1 0x268320, settled here), not
  `GetJumpFlag`. It is empty and void; `GetJumpFlag` returns 0. SOCOM 1's `GetJumpFlag`
  (0x276ed0) was the last `CSealCtrlAi` slot and has no SOCOM 2 slot, so it is removed.
- **0x2b1930** sits in a new `CSealCtrlAi` slot (+0xa4, between `NotifyTargetDown` and
  `UpdateViewCone`). Its pair with `AiStateIs`, which SOCOM 1 calls directly, is doubtful.
- **`OnWeaponHit`.** At `PushEventState`'s place it calls 0x33fb10, a forwarder of this+0x42c to
  0x33f8c0.
- **`PathFollowTick`.** At `GetAiAware(float)`'s place it calls 0x324a10, an unrelated
  action-map helper.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 4 | 4 | 0 |
| deviating | 155 | 152 | 3 (0x2a0e90, 0x2a0f40, 0x329df0) |
| deviating (weak) | 8 | 5 | 3 (0x2a00b0, 0x2a2970, 0x30a570) |
| unsure | 6 | 5 | 1 (0x29ff60) |
| new | 85 | 80 | 5 missed pairs: `FindPeekDir` 0x2a0200, `DoReaction` 0x2a1800, `taskParamCompare` 0x313f90, `PopAiState()` 0x329e90, `PopAiState(AI_STATE)` 0x329ea0 |
| removed | 24 | 23 | 1 missed pair (`DoReaction` 0x268a90) |

- **Sample.** 15 sampled rows: 14 confirmed, 1 wrong (0x329df0, which is `PushAiState`, not
  `taskFindParam`).
- **Cross-check.** 37 committed pairs in the four owner ranges lie outside the list. They were
  compared by vtable slots, call places, registrations and calls through the map:
  - 26 agree, and 9 agree in part.
  - 1 has no evidence of that kind: `GetFirepointNode` 0x315090, now called only through its
    vtable. It has the same code.
  - 1 differs: 0x298a60 / 0x2ef150 `PushAiState`. Only 1 of 37 call places agrees and 9
    disagree; see above.
- The tool's `unsure` rows were right 5 times in 6. Its weak pairs were wrong 3 times in 8.
