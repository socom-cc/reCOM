# Stage 2: the game module zSeal, list f (2026-12-15)

List `gamez/zSeal` letter f, made with `python tools/release/compare.py --lists gamez/zSeal` (sheet with
`--lane apache-proto --sheet "gamez/zSeal" --list f`) at HEAD b8f7d5c3. The pairing is the lane's map
(`compare.py --lane apache-proto`, see `comparison-start.md`). Checked by `apache-proto-check-g26`, who did
not write the tool. The list covers the owner files `seal.cpp`, `seal_unit.cpp`, `seal_control.cpp`,
`seal_ctrl.cpp` and `seal_ailines.cpp`. Rows as the map has them:

| rows | exact | deviating | unsure | new | removed |
|---|---|---|---|---|---|
| 283 uncertain | 3 | 133 (7 `weak`) | 10 | 96 (9 of them unplaced) | 41 |
| 15 sampled of 157 deviating rows (11 of them also uncertain) | | | | | |
| 29 exact rows, not listed (cross-checked) | | | | | |

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g26/`:

- callers and loaded addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data words);
- call lists were compared through the map, with the pair under test masked, to find what stands at a
  function's call place on the other side;
- the vtables of `CZSealBody`, `CSealCtrl`, `CSealUnit` and `CAiSBreach` were read slot by slot, with
  RTTI names;
- the three static initialisers' registered (object, destructor) pairs were traced;
- field offsets were read from the bodies (the `CSealStats` counters, the `CSealCtrl` zoom fields).

Ghidra was not needed. Every committed pair in the list's owner ranges was cross-checked, not only the
sample. The settled blocks of the unmerged notes `zSeal-a.md`, `zSeal-b.md` and `zSeal-c.md` were
treated as settled.

## What changed between SOCOM 1 and SOCOM 2

- **CSealStats** (`seal.cpp`). The counters are 16-bit and the record is 0x48 bytes. Fields moved
  (hits +0x4, shots +0x8, times hit +0x10, deaths +0x12, kills +0x16, bombs +0x1a, rescues +0x1c,
  times seen +0x1e, score +0x3c, hit ratio +0x44), and new counters came with new adders:
  - 0x28a960 (+0x28), 0x28a980 (+0x26), 0x28a9a0 (+0x22), 0x28a9c0 (+0x24);
  - scoring functions for kills, deaths, action animations, bomb plants and defuses (0x28aa90,
    0x28ab90, 0x28acf0, 0x28ad90, 0x28ae10, 0x28b540);
  - a second MVP counter 0x28b350; `UpdateMvpScore` now counts the MVP itself (SOCOM 1 counted inline
    in `CMPExitState::Init`);
  - a team score update 0x28a5b0 (a guess at the name): it sums the seals' scores per team into the two
    team valves and runs their callbacks; every score changer calls it.
- **CZSealBody movement.** `ComputeNextPosition` shrank from 13160 to 1484 bytes and `PrePostTick` grew
  from 8 to 7404 bytes. The work moved into new step functions (0x291500..0x292e60).
  `HandleSliding` is still there (0x291e90). The body now reaches `AnimSet::BaseAnim` through the
  wrapper 0x2b4ea0. `CurrentPickup` / `CurrentPickupSecondary` became 12-byte jumps to
  `FindNetPickup`, and `FindPickup` is gone. Several state changes split out of `PreTick`,
  `UpdateStance` and `OnActionButton` into new helpers (0x2894e0, 0x296690, 0x28b6a0..0x28bb10).
- **CSealCtrl.** The zoom fields moved down 4 bytes (level +0x128, increment +0x12c; SOCOM 1 +0x12c,
  +0x130). `TriggerPowerReset` is now 8 bytes. In the vtable (0x5544f0, 43 slots; SOCOM 1 39),
  `PerformCollisionActions` (+0x7c) is gone, so `PerformReticleActions` and `PerformProximityActions`
  moved up one slot; there are new slots at +0x90..+0x9c and +0xa4.
- **CSealUnit** (`seal_unit.cpp`), recompiled with the newer library:
  - `InitalizeSealUnit`, `CreateMultiPlayerUnits` and `SetFormation` now call `SealJoinUnit` and
    `Create` instead of inlining them, so they shrank to under half their size;
  - the list code splits into many small iterator helpers (0x31dcb0..0x31df00, 0x3222e0..0x322570);
  - `CSealUnit` has an out-of-line deleting destructor (0x322f90), and `UnInit` (0x321b20) deletes each
    unit through it (SOCOM 1 inlined the destructor into `UnInit`);
  - `HandleSupport` and `can_run_anim` are gone: `IssueCommand` does the work, with the animation part
    in the new 0x323c30;
  - `ConfirmCommand` (0x31fb20) was rewritten: it names its sound "SND_%02x_%s" through
    `CSealCtrl::GetCommandName`, and SOCOM 1's four name helpers are gone. Its callers are the new HUD
    order code (0x4ee5a0, 0x4ee6f0); SOCOM 1's `OrdersMenu` is gone;
  - `PlayRemoteMsg` (0x31ccb0) got two wrappers: 0x31d1a0 also sends the message over the network, and
    0x31bd30 is called by `IssueCommand`;
  - `IsMemberOfUnit(uint, ...)` (0x322990) gained an argument-swapping overload (0x322980).
- **seal_ailines.cpp.** `ai::DrawLine` is gone. A new 0x3338b0 sets the unit's line-colour statics.

## The 0.70 line

The deviating pairs of the list, every one checked:

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 44 | 43 | 1 (0x322f90 at 0.153: `CSealUnit`'s new deleting destructor, not `UnInit`) |
| 0.30 to 0.50 | 51 | 51 | 0 |
| 0.50 to 0.70 | 38 | 38 | 0 |
| 0.70 and above, sampled | 4 | 4 | 0 |
| 0.70 and above, all (cross-check) | 58 | 54 (2 left unsure: 0x31dcf0, 0x31dee0) | 2 (0x2ce3b0 and 0x344fb0, both `exact` at 1.000) |

Low similarity measured the compiler change, not identity. `CAiState::Reset` is right at 0.014, and 43
of 44 pairs below 0.30 are right. The one wrong deviating pair is the split of the unit teardown: the
tool paired the new destructor with `UnInit`. The two wrong pairs above the line are equal small
accessors:

- 0x2ce3b0 is one place off among the zoom getters;
- 0x344fb0 is a sound-unit getter that has the same bytes as `GetConfirmVoiceCommands`.

The tool's errors gather outside the deviating class:

- `unsure`: 10 rows, 2 wrong;
- `new` and `removed`: 12 missed pairs, found by call places, field offsets and order.

## Checked rows

Every uncertain row has its verdict and reason in [Settled pairs](#settled-pairs). Confirmed pairs
give the caller places that agree through the map, the paired calls both sides share, or the vtable
slot or registration. A new or removed row that pairs with another row appears as one paired line.

The sampled deviating rows (15), all confirmed:

- 0x2887c0 `DeleteHostageAnchor`, 0x289890 `DecrZoomState`, 0x28a430 `GetCurrentColor`;
- 0x28c260 `ExecuteAction_PickupBuddy`, 0x28d360 `GetTimeDead`, 0x28e9c0 `HandleWeaponIntersect`;
- 0x28ef00 `PrePostTick` (vtable +0x1c);
- 0x2ce300 `SetLowRumbleTime`, 0x2ce430 `SetCameraZoom` (stores at the moved zoom fields);
- 0x2cec60 `SampleActionAvailable`, 0x2cfbc0 `TickAimPitch`, 0x2d2a50 `SetTrigger(bool)`;
- 0x2d2db0 `OnSetHealth` (+0x54), 0x2d2eb0 `OnStunDamage` (+0x50), 0x31bf20 `CSealUnit::GetCenter`.

The vtable slots used, read from SOCOM 2's vtables and checked against SOCOM 1's:

- `CZSealBody` 0x5541c0 (25 slots; SOCOM 1 0x4899f0, 21):
  - +0x8 destructor;
  - +0x14 PreTick, +0x18 Tick, +0x1c PrePostTick, +0x20 PostTick, +0x24 PostPostTick;
  - +0x28 ComputeNextPosition;
  - +0x3c/+0x40 the two `TeleportTo`s, +0x58 OnDeath.

  `CEntity` added +0xc and dropped `PostPreTick` (SOCOM 1 +0x18). There are new slots at +0x5c, +0x60
  and +0x68, and `GetFirepointNode` is at +0x64.
- `CSealCtrl` 0x5544f0:
  - +0x8 destructor;
  - +0xc PreTick, +0x10 Tick, +0x14 PostMortemPreTick, +0x18 OnDeath;
  - +0x24 PlayAiSound, +0x3c PostTick, +0x40 Initalize;
  - +0x4c OnWeaponHit, +0x50 OnStunDamage, +0x54 OnSetHealth;
  - +0x74 PerturbAimVector, +0x78 OnActionButton;
  - +0x7c PerformReticleActions (SOCOM 1 +0x80), +0x80 PerformProximityActions (SOCOM 1 +0x84).
- `CSealUnit` 0x554690: +0x8 IssueCommand, +0xc AllowCommand.
- `CAiSBreach` 0x554850: destructor at +0x4c (SOCOM 1 +0x38). `CAiState` gained four slots in front of
  it (+0x3c..+0x48) and one at +0x14.

## Settled pairs

Two rows of the list were settled earlier with the same verdict and are not repeated: 0x31f8e0 new
(`apache-proto-check-g10`) and removed 0x2e4830 `SetConfirmVoiceCommands` (`apache-proto-check-g4`).

```
release	prototype	basis	checker	date
0x2887c0	0x251770	CZSealBody::DeleteHostageAnchor: 3 caller places agree; 1 of 1 paired calls common; sampled	apache-proto-check-g26	2026-12-15
0x2887f0	0x2517a0	CreateHostageAnchor: 2 caller places agree; 4 of 5 paired calls common; the four AddColor calls became one call to the new 0x2889b0; both use the "seal.cpp" string	apache-proto-check-g26	2026-12-15
0x2889b0	new	sets the four compass-anchor colours (CCompassAnchor::AddColor inlined four times, same colour constants); split out of CreateHostageAnchor	apache-proto-check-g26	2026-12-15
0x288ed0	new	remote-detonation check called near the end of CZSealBody::Tick (calls RemoteDetonate and the new 0x3900d0..0x390500)	apache-proto-check-g26	2026-12-15
0x289060	0x251b70	CloseHeartbeatSounds: equal bytes; its caller place agrees	apache-proto-check-g26	2026-12-15
0x2890c0	0x251bd0	OpenHeartbeatSounds: equal bytes; its caller place agrees	apache-proto-check-g26	2026-12-15
0x289110	0x251c20	CZSealBody::UnMakeGhost: 1 caller place agrees; 5 of 5 paired calls common	apache-proto-check-g26	2026-12-15
0x2892c0	0x251d90	CZSealBody::MakeGhost: in the changed block of its caller; 5 of 6 paired calls common	apache-proto-check-g26	2026-12-15
0x2894e0	new	reset on death or hit (ResetGear, DropBody, AbortWeapon, ReleaseLadder, ClearToBase, PushBlend), split out of CZSealBody::PreTick	apache-proto-check-g26	2026-12-15
0x289890	0x252050	CZSealBody::DecrZoomState: 1 caller place agrees; 3 of 7 paired calls common	apache-proto-check-g26	2026-12-15
0x289a40	0x252150	CZSealBody::IncrZoomState: 1 caller place agrees; 1 of 7 paired calls common	apache-proto-check-g26	2026-12-15
0x289d20	0x2522a0	CZSealBody::SetCurZoomState: 5 caller places agree; 10 of 12 paired calls common	apache-proto-check-g26	2026-12-15
0x289fd0	new	zoom helper of SetCurZoomState (virtual +0x2c through +0xc0, fields +0xd0/+0xd4)	apache-proto-check-g26	2026-12-15
0x28a090	0x252620	CZSealBody::CurrentPickupSecondary: reads +0x150 (was +0x154) and now jumps to FindNetPickup; its place in UpdateDriverPickup agrees	apache-proto-check-g26	2026-12-15
0x28a0a0	0x252650	CZSealBody::CurrentPickup: reads +0x14c (was +0x150) and now jumps to FindNetPickup; call 0 in UpdateDriverPickup agrees	apache-proto-check-g26	2026-12-15
0x28a0b0	0x252680	CZSealBody::CompassAnchor_MPBase: 2 caller places agree	apache-proto-check-g26	2026-12-15
0x28a0d0	0x2526a0	CZSealBody::CompassAnchor_MPBomb: 3 caller places agree	apache-proto-check-g26	2026-12-15
0x28a0f0	0x2526c0	CCompass::DeleteAnchor: 15 caller places agree; 2 of 3 paired calls common	apache-proto-check-g26	2026-12-15
0x28a200	0x2527d0	CCompass::CreateAnchor: 6 caller places agree; 3 of 5 paired calls common	apache-proto-check-g26	2026-12-15
0x28a430	0x252a10	CCompassAnchor::GetCurrentColor: 1 caller place agrees; sampled	apache-proto-check-g26	2026-12-15
0x28a4d0	0x252bc0	CZSealBody::ActionSelectionMask: 2 caller places agree	apache-proto-check-g26	2026-12-15
0x28a4f0	0x252c20	CZSealBody::ActionAvailableMask: 18 caller places agree	apache-proto-check-g26	2026-12-15
0x28a5b0	new	team score update (a guess): sums the seals' scores per team and stores them in the two team valves, then MakeCallbacks; called by every score changer	apache-proto-check-g26	2026-12-15
0x28a7c0	0x252db0	CSealStats::Shot: 2 caller places agree; counts shots in the 16-bit +0x8 and stores the hit ratio at +0x44	apache-proto-check-g26	2026-12-15
0x28a920	0x252ef0	CSealStats::IncrPrimaryRoundsFired: its place in CZKit::Fire agrees; adds to the 16-bit +0x2e (the secondary twin 0x28a900 adds to +0x30)	apache-proto-check-g26	2026-12-15
0x28a960	new	adds to the 16-bit counter +0x28; caller CAiSHostage::Tick; the tool's IncrTimesSeen pair is wrong (see 0x28a9e0)	apache-proto-check-g26	2026-12-15
0x28a980	new	adds to the 16-bit counter +0x26; caller CAiSHostage::Tick	apache-proto-check-g26	2026-12-15
0x28a9a0	new	adds to the 16-bit counter +0x22; caller HandleKiller, after Kill	apache-proto-check-g26	2026-12-15
0x28a9c0	new	adds to the 16-bit counter +0x24; caller HandleKiller	apache-proto-check-g26	2026-12-15
0x28a9e0	0x252f10	CSealStats::IncrTimesSeen: at its place in CSealCtrlAi::OnSetTargetVisible (between EnemyCallout and GetWeaponState); adds to +0x1e	apache-proto-check-g26	2026-12-15
0x28aa00	0x252f20	CSealStats::Reset: 2 caller places agree; zeroes the halfwords +0x0..+0x42 and the float +0x44	apache-proto-check-g26	2026-12-15
0x28aa90	new	score change for a kill (+0xc, +0xe, score, team valve +0x70); caller HandleKiller	apache-proto-check-g26	2026-12-15
0x28ab90	new	score change before Death (+0x18); caller HandleKiller	apache-proto-check-g26	2026-12-15
0x28ac70	0x253070	CSealStats::Rescue: 2 caller places agree; adds to the 16-bit +0x1c	apache-proto-check-g26	2026-12-15
0x28acf0	new	counts an action animation (+0x3a) and updates the score; callers ActionAnimPacketHandler, NetSendActionAnim, 0x233170	apache-proto-check-g26	2026-12-15
0x28ad90	new	counts a bomb plant (+0x38) and updates the score; caller ChangeBombState after HandlePlaceMPBomb	apache-proto-check-g26	2026-12-15
0x28ae10	new	counts a defuse (+0x36, +0x32 through 0x28b540) and updates the score; caller ChangeBombState after HandleBombDefuse	apache-proto-check-g26	2026-12-15
0x28af10	0x2530e0	CSealStats::Bomb: its caller place agrees; adds to the 16-bit +0x1a	apache-proto-check-g26	2026-12-15
0x28b060	0x253150	CSealStats::Hit: 2 caller places agree; adds to the 16-bit +0x4	apache-proto-check-g26	2026-12-15
0x28b1f0	0x2532f0	CSealStats::Pack: its caller place agrees; packs the same counters from their new offsets	apache-proto-check-g26	2026-12-15
0x28b2d0	0x252d00	CSealStats::UpdateMvpScore: at the first of SOCOM 1's two places in CMPExitState::Init; now counts the MVP itself (+0x3e) and adds 5 to the score (SOCOM 1 counted inline)	apache-proto-check-g26	2026-12-15
0x28b350	new	counts the second MVP award (+0x42) and adds to the score; at the second of SOCOM 1's two places in CMPExitState::Init (SOCOM 1 counted inline)	apache-proto-check-g26	2026-12-15
0x28b3d0	0x252f80	CSealStats::Kill: its place in HandleKiller agrees; adds to the 16-bit +0x16	apache-proto-check-g26	2026-12-15
0x28b450	0x253390	CSealStats::DeductKill: its caller place agrees; subtracts from +0x14	apache-proto-check-g26	2026-12-15
0x28b540	new	score helper calling through member pointers (__ptmf_scall); callers Bomb and 0x28ae10	apache-proto-check-g26	2026-12-15
0x28b6a0	new	drops or stows the held item (IsFalling, GetSelectedItemNum, SetCurItemByIndex, RemoveItemAndAmmo, SetCurZoomState); callers OnDeath, ~CZSealBody, StabBuddy, OnActionButton and others	apache-proto-check-g26	2026-12-15
0x28b980	new	action-button helper (IsFalling, BaseAnim wrapper, 0x28bb10); callers OnActionButton, 0x3406e0	apache-proto-check-g26	2026-12-15
0x28bb10	new	item switch with the new turret scope view 0x3e3ce0 (GetSelectedItemNum, GetNumItems, HasItem); callers 0x23e7e0, 0x28b980	apache-proto-check-g26	2026-12-15
0x28c0c0	0x253530	CZSealBody::ExecuteAction_ApplyRestraint: 1 caller place agrees; 1 of 1 paired calls common	apache-proto-check-g26	2026-12-15
0x28c100	0x253580	CZSealBody::ExecuteAction_CQBAttack: 2 caller places agree; 5 of 7 paired calls common	apache-proto-check-g26	2026-12-15
0x28c1f0	0x2536b0	CZSealBody::ExecuteAction_KnifeAttack: 1 caller place agrees; 1 of 1 paired calls common	apache-proto-check-g26	2026-12-15
0x28c260	0x253700	CZSealBody::ExecuteAction_PickupBuddy: 1 caller place agrees; 1 of 1 paired calls common	apache-proto-check-g26	2026-12-15
0x28c2a0	0x253750	CZSealBody::SetSnakePathUpdate: 2 caller places agree; 2 of 2 paired calls common	apache-proto-check-g26	2026-12-15
0x28c330	0x2537d0	TeleportTo(const CMatrix*): CZSealBody vtable +0x40 on both sides	apache-proto-check-g26	2026-12-15
0x28c3e0	0x2538c0	TeleportTo(const CPnt3D*, const CQuat*): CZSealBody vtable +0x3c on both sides	apache-proto-check-g26	2026-12-15
0x28c4a0	0x2539b0	CZSealBody::RetreatPiggyBack: 1 caller place agrees; 2 of 3 paired calls common	apache-proto-check-g26	2026-12-15
0x28c680	0x253af0	CZSealBody::AdvancePiggyBack: in the changed block of its caller; 2 of 3 paired calls common	apache-proto-check-g26	2026-12-15
0x28c870	0x253c20	CZSealBody::PostMortemPreTick: same table words; 4 of 12 paired calls common	apache-proto-check-g26	2026-12-15
0x28cc10	0x253e40	_rethrow_grenade: 1 caller place agrees; 1 of 1 paired calls common	apache-proto-check-g26	2026-12-15
0x28ccb0	0x253f10	CZSealBody::SetHealth: 5 caller places agree	apache-proto-check-g26	2026-12-15
0x28cd70	0x254020	CZSealBody::AnnounceKill: 8 caller places agree; 6 of 10 paired calls common	apache-proto-check-g26	2026-12-15
0x28cfb0	0x2541f0	CZSealBody::OnDeath: vtable +0x58 on both sides	apache-proto-check-g26	2026-12-15
0x28d360	0x2544c0	CZSealBody::GetTimeDead: 2 caller places agree; sampled	apache-proto-check-g26	2026-12-15
0x28d3a0	0x254500	CZSealBody::NormalizeToTerrain: 1 caller place agrees; 7 of 10 paired calls common	apache-proto-check-g26	2026-12-15
0x28d6e0	0x254830	CZSealBody::PostComputeNextPosition: 1 caller place agrees; 34 of 57 paired calls common	apache-proto-check-g26	2026-12-15
0x28e770	new	throw-path check (GetThrowAnim, GetDynamics, Transform, CWorld::GetIntersect); caller CZKit::HandleFireWeapon	apache-proto-check-g26	2026-12-15
0x28e9c0	0x255900	HandleWeaponIntersect: only caller CZSealBody::Tick on both sides; 15 of 20 paired calls common	apache-proto-check-g26	2026-12-15
0x28ef00	0x255d80	PrePostTick: CZSealBody vtable +0x1c on both sides; grew from 8 to 7404 bytes, taking over work of ComputeNextPosition	apache-proto-check-g26	2026-12-15
0x290bf0	0x255da0	IsStanceBlocked: same callee sequence (Normalize, Scale, Add, Align, Sub, Apply, Add, GetNearestBlockingHit); its caller is the new 0x296690, split out of UpdateStance	apache-proto-check-g26	2026-12-15
0x290f30	0x256090	ComputeNextPosition: CZSealBody vtable +0x28 on both sides; shrank from 13160 to 1484 bytes (HandleSliding is 0x291e90)	apache-proto-check-g26	2026-12-15
0x291500	new	traversal test split out of the movement code (GetIntersectedEdgePoint, PartInSpace, GetIntersect); caller CanTraverse	apache-proto-check-g26	2026-12-15
0x291810	new	body-part position step of PrePostTick (PartInSpace, Transform)	apache-proto-check-g26	2026-12-15
0x2919a0	new	bounding-box step of PrePostTick (GetBBox, fabsf)	apache-proto-check-g26	2026-12-15
0x291b20	new	animation root-motion step of ComputeNextPosition (LinearWeight, _close_enough, PartInSpace, Apply)	apache-proto-check-g26	2026-12-15
0x291d70	new	scaling step of PrePostTick	apache-proto-check-g26	2026-12-15
0x291e90	0x259400	CZSealBody::HandleSliding: at its place in ComputeNextPosition; same callees in order (SealGetAltitude, fabsf, BaseAnim, PushBlend, PopBlend, Top, HandleLanding) and the same 0.1 constant	apache-proto-check-g26	2026-12-15
0x292400	new	delayed intersection request of PrePostTick (RegIntersectDelayed)	apache-proto-check-g26	2026-12-15
0x2924d0	new	caller CCoreState::Init; runs 0x2925e0	apache-proto-check-g26	2026-12-15
0x2925e0	new	animation blend set-up (BaseAnim wrapper, 0x292cf0, 0x292e60); caller 0x2924d0	apache-proto-check-g26	2026-12-15
0x292bf0	new	tests the top animation blend against four base animations; called by many AI ticks (CheckStuck, LadderClimbTick, SetAiMode, PlayAnim)	apache-proto-check-g26	2026-12-15
0x292cf0	new	blend weight sum (CSequence::Weight); caller 0x2925e0	apache-proto-check-g26	2026-12-15
0x292e60	new	vector maths step of 0x2925e0	apache-proto-check-g26	2026-12-15
0x2934b0	0x2598e0	CZSealBody::CollidePlayers: 1 caller place agrees; 18 of 23 paired calls common	apache-proto-check-g26	2026-12-15
0x293ea0	0x25a460	collideCylinders: 1 caller place agrees; 1 of 1 paired calls common	apache-proto-check-g26	2026-12-15
0x294210	0x25a8d0	CZSealBody::PostTick: vtable +0x20 on both sides	apache-proto-check-g26	2026-12-15
0x2945f0	0x25abd0	CZSealBody::UpdateAiEvent: 1 caller place agrees; 4 of 8 paired calls common	apache-proto-check-g26	2026-12-15
0x294a30	0x25b160	CZSealBody::Tick: vtable +0x18 (SOCOM 1 +0x14; CEntity gained +0xc and lost PostPreTick)	apache-proto-check-g26	2026-12-15
0x295880	0x25bcd0	CZSealBody::PreTick: vtable +0x14 (SOCOM 1 +0x10)	apache-proto-check-g26	2026-12-15
0x295fb0	new	node helper; callers CSealCtrl::OnDeath, ReCreate	apache-proto-check-g26	2026-12-15
0x296080	0x25c3f0	CZSealBody::UpdateLODFlags: in the changed block of its caller; 5 of 5 paired calls common	apache-proto-check-g26	2026-12-15
0x296570	0x25c990	CZSealBody::UpdateStance: 1 caller place agrees; 6 of 17 paired calls common	apache-proto-check-g26	2026-12-15
0x296690	new	stance check split out of UpdateStance (IsJumping, OKToStand, IsStanceBlocked, CanCrouch)	apache-proto-check-g26	2026-12-15
0x296950	0x25cc00	CZSealBody::AddWeapon: 2 caller places agree; 7 of 7 paired calls common	apache-proto-check-g26	2026-12-15
0x296aa0	0x25cd50	~CZSealBody: vtable +0x8 on both sides	apache-proto-check-g26	2026-12-15
0x2973a0	new	frees a two-word member; callers CZSealBody constructor and destructor	apache-proto-check-g26	2026-12-15
0x2973f0	0x25d520	CZSealBody::GetRootPart: 1 caller place agrees; same table words	apache-proto-check-g26	2026-12-15
0x2974a0	0x25d5e0	CZSealBody::CZSealBody: 2 caller places agree; 76 of 90 paired calls common	apache-proto-check-g26	2026-12-15
0x298650	new	vector destructor (two frees); caller ~CObjAnims	apache-proto-check-g26	2026-12-15
0x2986c0	new	clears two words; caller the CZSealBody constructor	apache-proto-check-g26	2026-12-15
0x2987c0	0x25ee40	clear: 2 caller places agree	apache-proto-check-g26	2026-12-15
0x2987d0	0x25ee90	~CCompass: __sinit_seal.cpp registers it for the same object (third registration) on both sides	apache-proto-check-g26	2026-12-15
0x298850	0x25ef00	~vector<ANIM_ADD*>: __sinit_seal.cpp registers it for the same object (second registration) on both sides	apache-proto-check-g26	2026-12-15
0x2cd8a0	0x28f160	CSealCtrl::TickMPBomb: 1 caller place agrees; 5 of 5 paired calls common	apache-proto-check-g26	2026-12-15
0x2cda30	0x28f2e0	CSealCtrl::PerturbAimVector: vtable +0x74 on both sides	apache-proto-check-g26	2026-12-15
0x2cdbd0	0x293390	CPnt3D::operator+: equal bytes; a weak copy emitted at its first user, now PerturbAimVector (SOCOM 1: CSealCtrl::PostTick), so it sits in seal_ctrl.cpp's run	apache-proto-check-g26	2026-12-15
0x2cdc20	0x2933e0	CPnt3D::operator*: equal bytes; a weak copy emitted at its first user, now PerturbAimVector (SOCOM 1: CSealCtrl::PostTick)	apache-proto-check-g26	2026-12-15
0x2cdd20	0x28f4e0	CSealCtrl::SetViewRange: 2 caller places agree	apache-proto-check-g26	2026-12-15
0x2cdd70	0x28f600	CSealCtrl::PostMortemPreTick: vtable +0x14 on both sides	apache-proto-check-g26	2026-12-15
0x2ce060	0x28f6c0	CSealCtrl::GetSpeedFromThrottle: 1 caller place agrees; 2 of 2 paired calls common	apache-proto-check-g26	2026-12-15
0x2ce0f0	0x28f770	CSealCtrl::GetThrottleFromSpeed: 1 caller place agrees; 2 of 2 paired calls common	apache-proto-check-g26	2026-12-15
0x2ce180	0x28f820	CSealCtrl::TickRumbler: 1 caller place agrees	apache-proto-check-g26	2026-12-15
0x2ce300	0x28f940	CSealCtrl::SetLowRumbleTime: 5 caller places agree	apache-proto-check-g26	2026-12-15
0x2ce360	0x28f9a0	CSealCtrl::SetHighRumbleTime: 2 caller places agree	apache-proto-check-g26	2026-12-15
0x2ce3b0	0x28f9f0	CSealCtrl::GetZoomIncrement: reads +0x12c (SOCOM 1 +0x130); the second call in CameraZoom::HandleNewZoom; the tool's exact pair with GetZoomLevel is one place off (GetZoomLevel is 0x2ce3d0)	apache-proto-check-g26	2026-12-15
0x2ce3d0	0x28fa10	CSealCtrl::GetZoomLevel: reads +0x128 (SOCOM 1 +0x12c); the first call in CameraZoom::HandleNewZoom; SetCameraZoom stores level and increment at +0x128/+0x12c, SOCOM 1 at +0x12c/+0x130	apache-proto-check-g26	2026-12-15
0x2ce430	0x28fa70	CSealCtrl::SetCameraZoom: 2 caller places agree; sampled	apache-proto-check-g26	2026-12-15
0x2ce4f0	0x28fb40	CSealCtrl::TriggerPowerReset: now 8 bytes (clears +0x11c); its places in Binocs_Enabled, SetItemByIndex, HandleFireWeapon, SetCurItemByIndex and SetCurItemEnum agree; between ClearPadButtons and OnActionButton on both sides	apache-proto-check-g26	2026-12-15
0x2ce500	0x28fbc0	CSealCtrl::OnActionButton: vtable +0x78 on both sides	apache-proto-check-g26	2026-12-15
0x2cec60	0x290100	CSealCtrl::SampleActionAvailable: in the changed block of its caller; 17 of 18 paired calls common	apache-proto-check-g26	2026-12-15
0x2cef10	0x290360	CSealCtrl::PerformProximityActions: vtable +0x80 (SOCOM 1 +0x84; PerformCollisionActions' slot +0x7c is gone)	apache-proto-check-g26	2026-12-15
0x2cf3a0	0x290770	CSealCtrl::PerformReticleActions: vtable +0x7c (SOCOM 1 +0x80)	apache-proto-check-g26	2026-12-15
0x2cf440	0x290860	CSealCtrl::TickPickups: 2 caller places agree; 11 of 12 paired calls common	apache-proto-check-g26	2026-12-15
0x2cf790	0x290ba0	CSealCtrl::TickVictims: 2 caller places agree	apache-proto-check-g26	2026-12-15
0x2cf9f0	0x290d30	CSealCtrl::CanPerformAction: 4 caller places agree; 3 of 3 paired calls common	apache-proto-check-g26	2026-12-15
0x2cfb00	0x290e30	CSealCtrl::CanPlaceBomb: 1 caller place agrees; 2 of 2 paired calls common	apache-proto-check-g26	2026-12-15
0x2cfbc0	0x290ee0	CSealCtrl::TickAimPitch: 4 caller places agree; 2 of 4 paired calls common	apache-proto-check-g26	2026-12-15
0x2d0040	new	fire-mode button handling (GetButtonState, CycleFireMode), split out of CSealCtrl::PreTick	apache-proto-check-g26	2026-12-15
0x2d0160	new	button test (GetButtonState); caller CheckAnim	apache-proto-check-g26	2026-12-15
0x2d01d0	0x291130	CSealCtrl::PreTick: vtable +0xc on both sides	apache-proto-check-g26	2026-12-15
0x2d1a00	0x292490	CSealCtrl::ThrottlesPreTick: in the changed block of its caller; 17 of 17 paired calls common	apache-proto-check-g26	2026-12-15
0x2d2090	0x292b20	OKToPeek: in the changed block of its caller; 7 of 9 paired calls common	apache-proto-check-g26	2026-12-15
0x2d2240	0x292dc0	CSealCtrl::Tick: vtable +0x10 on both sides	apache-proto-check-g26	2026-12-15
0x2d23c0	0x292f30	CSealCtrl::PostTick: vtable +0x3c on both sides	apache-proto-check-g26	2026-12-15
0x2d27c0	new	inline helper: copies a point and a direction and scales the direction (ballistic set-up); callers CSealCtrl::PostTick, 0x2f1070, TickExplosives	apache-proto-check-g26	2026-12-15
0x2d2880	new	inline helper: x*x + z*z of a CPnt3D; same callers as 0x2d27c0	apache-proto-check-g26	2026-12-15
0x2d28a0	0x293430	CDynGrenade::ComputeTimeToImpact: caller CSealCtrl::PostTick agrees (new callers 0x2f1070, TickExplosives)	apache-proto-check-g26	2026-12-15
0x2d2970	0x293480	CDynGrenade::ComputeElevOfs: 2 caller places agree	apache-proto-check-g26	2026-12-15
0x2d29b0	0x2934f0	CDynGrenade::ComputeMaxVel: 2 caller places agree	apache-proto-check-g26	2026-12-15
0x2d2a10	0x293580	CSealCtrl::SetMenuState: 8 caller places agree	apache-proto-check-g26	2026-12-15
0x2d2a50	0x2935b0	CSealCtrl::SetTrigger(bool): its places in ChooseWeapon, AttackTick, CAiState::Signal and CSealCtrlSquirm::PreTick agree	apache-proto-check-g26	2026-12-15
0x2d2ad0	0x293620	CSealCtrl::SetTrigger: 2 caller places agree	apache-proto-check-g26	2026-12-15
0x2d2b60	0x2936a0	CSealCtrl::PlayAiSound: vtable +0x24 on both sides	apache-proto-check-g26	2026-12-15
0x2d2c60	0x2936f0	CSealCtrl::OnDeath: vtable +0x18 on both sides	apache-proto-check-g26	2026-12-15
0x2d2db0	0x2937f0	CSealCtrl::OnSetHealth: vtable +0x54 on both sides	apache-proto-check-g26	2026-12-15
0x2d2eb0	0x2938f0	CSealCtrl::OnStunDamage: vtable +0x50 on both sides	apache-proto-check-g26	2026-12-15
0x2d3090	0x293a80	CSealCtrl::OnWeaponHit: vtable +0x4c on both sides	apache-proto-check-g26	2026-12-15
0x2d30d0	0x293ac0	CSealCtrl::Initalize: vtable +0x40 on both sides	apache-proto-check-g26	2026-12-15
0x2d3350	0x293d30	~CSealCtrl: vtable +0x8 on both sides	apache-proto-check-g26	2026-12-15
0x2d33b0	0x293db0	CSealCtrl::CSealCtrl: 7 caller places agree; 8 of 9 paired calls common	apache-proto-check-g26	2026-12-15
0x2d3910	new	reads and stores a global byte flag (gp -0x777c); callers CTStopAll::Tick, PlayCamera, CleanupCamera	apache-proto-check-g26	2026-12-15
0x2d3930	0x294470	ai::DrawFunc<11CDynGrenade>: 1 caller place agrees; 15 of 19 paired calls common	apache-proto-check-g26	2026-12-15
0x31bf20	0x2e0880	CSealUnit::GetCenter: 1 caller place agrees; 4 of 8 paired calls common	apache-proto-check-g26	2026-12-15
0x31c120	0x2e0a80	CSealUnit::GetMaxDistSq: 2 caller places agree; 1 of 5 paired calls common	apache-proto-check-g26	2026-12-15
0x31c280	0x2e0d70	CSealUnit::CheckPathProximity: 1 caller place agrees; 1 of 7 paired calls common	apache-proto-check-g26	2026-12-15
0x31c440	0x2e0f70	CZSealBody::CheckPathProximity: in the changed block of its caller; 3 of 3 paired calls common	apache-proto-check-g26	2026-12-15
0x31c6e0	0x2e1220	CSealUnit::GetMyPointOutAnimStart: 1 caller place agrees; 5 of 8 paired calls common	apache-proto-check-g26	2026-12-15
0x31c8d0	0x2e1490	CSealUnit::GetMyPointOutTurnDir: 1 caller place agrees	apache-proto-check-g26	2026-12-15
0x31ca20	new	picks a seal from the unit's member lists (+0x68, +0x80, +0xc0); caller 0x31fc20	apache-proto-check-g26	2026-12-15
0x31cb80	new	walks the unit's four member lists (+0x68, +0x8c, +0x74, +0x80); called by every join and leave function and by IssueCommand	apache-proto-check-g26	2026-12-15
0x31ccb0	0x2e1600	PlayRemoteMsg (the body): same strings "unknown" and "%s : %s", GetSOUPString, sprintf, GetCharacter, GetSoundByName; its callers are the new wrappers 0x31d1a0 and 0x31bd30	apache-proto-check-g26	2026-12-15
0x31d1a0	new	wrapper at PlayRemoteMsg's places (MessagePacketHandler, AnnounceKill, OnCommand, Fire): sends the message (SendMessageMessage) and plays it through 0x31ccb0	apache-proto-check-g26	2026-12-15
0x31d250	0x2e1a20	CSealUnit::TickAll: 1 caller place agrees; 1 of 3 paired calls common	apache-proto-check-g26	2026-12-15
0x31d2d0	0x2e1ad0	CSealUnit::Tick: in the changed block of its caller; 8 of 29 paired calls common	apache-proto-check-g26	2026-12-15
0x31dac0	0x2e2700	CSealUnit::GetTail: in the changed block of its caller	apache-proto-check-g26	2026-12-15
0x31dcb0	new	list iterator accessor of GetTail (newer library)	apache-proto-check-g26	2026-12-15
0x31dcc0	new	list iterator accessor of GetTail (newer library)	apache-proto-check-g26	2026-12-15
0x31dcd0	new	list iterator accessor of GetTail, GetLeader and DistributeNotify (newer library)	apache-proto-check-g26	2026-12-15
0x31dce0	new	list iterator accessor of GetTail (newer library)	apache-proto-check-g26	2026-12-15
0x31dd00	0x2e2840	CSealUnit::GetLeader: 2 caller places agree; 3 of 4 paired calls common	apache-proto-check-g26	2026-12-15
0x31deb0	new	list accessor of GetLeader (newer library); stands at list front's place	apache-proto-check-g26	2026-12-15
0x31dec0	new	list accessor of GetLeader (newer library); stands at list front's place	apache-proto-check-g26	2026-12-15
0x31ded0	new	list accessor of GetLeader (newer library)	apache-proto-check-g26	2026-12-15
0x31def0	new	list accessor of GetLeader (newer library)	apache-proto-check-g26	2026-12-15
0x31df00	new	list accessor of GetLeader (newer library)	apache-proto-check-g26	2026-12-15
0x31df10	0x2e2970	CSealUnit::CommandNotifyFromChild: 1 caller place agrees	apache-proto-check-g26	2026-12-15
0x31e080	0x2e2b30	CSealUnit::IssueCommand: CSealUnit vtable +0x8 on both sides	apache-proto-check-g26	2026-12-15
0x31f630	0x2e4390	~CAiSBreach: CAiSBreach vtable +0x4c (SOCOM 1 +0x38; CAiState gained four slots before it)	apache-proto-check-g26	2026-12-15
0x31f6b0	new	random timer set-up (rand); callers IssueCommand, CAiState::Create	apache-proto-check-g26	2026-12-15
0x31f730	0x2e43f0	CAiState::Reset: 28 caller places agree	apache-proto-check-g26	2026-12-15
0x31f920	new	calls virtual +0x38 through +0xc0; callers IssueCommand, GetFollowMaster	apache-proto-check-g26	2026-12-15
0x31f9d0	new	returns this+0xe4; only caller IssueCommand; the tool's pair with compressed_pair::second (returns this) is wrong	apache-proto-check-g26	2026-12-15
0x31f9e0	new	calls virtual +0x30 through +0xc0; caller IssueCommand (at HandleSupport's place)	apache-proto-check-g26	2026-12-15
0x31fa20	0x2e4480	CSealUnit::GetUnitLeaderHandle: same shape (virtual +0x38 through +0xc0, then the byte +0x274, was +0x284); its caller is ConfirmCommand 0x31fb20	apache-proto-check-g26	2026-12-15
0x31fb20	0x2e45b0	CSealUnit::ConfirmCommand, reworked: follows GetUnitLeaderHandle on both sides; tests the confirm-voice flag (gp -0x726c, read by UIInitializeOptions where SOCOM 1 called GetConfirmVoiceCommands), calls GetUnitLeaderHandle and plays an "SND_%02x_%s" sound named through GetCommandName; SOCOM 1 built "SND_%s_%d_WILL_..." names through four helpers. Callers: the new HUD order code 0x4ee5a0/0x4ee6f0 (SOCOM 1: OrdersMenu)	apache-proto-check-g26	2026-12-15
0x31fc20	new	plays a unit response for a seal picked by 0x31ca20 (PlayUnitResponse twice); caller the HUD code 0x4ed7b0	apache-proto-check-g26	2026-12-15
0x31fc90	0x2e5150	CSealUnit::PlayUnitResponse: 1 caller place agrees	apache-proto-check-g26	2026-12-15
0x31fee0	0x2e5990	CSealUnit::VoiceHandSignal: in the changed block of its caller; 5 of 11 paired calls common	apache-proto-check-g26	2026-12-15
0x3202c0	0x2e6070	CSealUnit::SetFormation: at its places in IssueCommand; calls CZSealBody::IssueCommand twice on both sides	apache-proto-check-g26	2026-12-15
0x320410	new	follow-state refresh of the members (GetLeader, GetAiState, 0x3309c0, 0x31cb80; sets +0x9e); callers Tick, CreateSinglePlayerUnits, SealJoinUnit	apache-proto-check-g26	2026-12-15
0x3205e0	new	fills a static formation-offset table (0x5c1880..0x5c18ac); callers 0x3309c0, CAiSFollow::OnSignal	apache-proto-check-g26	2026-12-15
0x320780	0x2e63e0	AddBreachMember: in the changed block of its caller; 5 of 5 paired calls common	apache-proto-check-g26	2026-12-15
0x3209a0	new	copies a CPnt3D; caller AddBreachMember	apache-proto-check-g26	2026-12-15
0x3209c0	new	copies a breach member record (list assign and 0x14..0x4c fields); caller AddBreachMember	apache-proto-check-g26	2026-12-15
0x320b00	0x2e6620	SetupActionCommand: 1 caller place agrees; 6 of 6 paired calls common	apache-proto-check-g26	2026-12-15
0x320e20	0x2e6880	CanDeployAtAction: 1 caller place agrees; 6 of 9 paired calls common	apache-proto-check-g26	2026-12-15
0x3210d0	0x2e6b70	CanUseAction: in the changed block of its caller; 3 of 3 paired calls common	apache-proto-check-g26	2026-12-15
0x321290	0x2e6d50	CSealUnit::CreateSinglePlayerUnits: 2 caller places agree; 4 of 59 paired calls common	apache-proto-check-g26	2026-12-15
0x3215f0	0x2e7820	CSealUnit::InitalizeSealUnit: at its places in CSpawners::Tick and CreateSinglePlayerUnits (new caller CTTeam::Tick); per-team joins, SealJoinUnit now out of line	apache-proto-check-g26	2026-12-15
0x321910	0x2e8010	CSealUnit::CreateMultiPlayerUnits: at its place in CMission::Open; creates 8 units, then joins the players (ftsGetPlayer twice); the radio-channel valve is gone	apache-proto-check-g26	2026-12-15
0x321b20	0x2e8b40	CSealUnit::UnInit: at its places in CMission::Close and ReOpen_Unload1; walks the unit list and deletes each unit through 0x322f90	apache-proto-check-g26	2026-12-15
0x321bc0	new	target check split out of PrivateNotify (FindTarget, IsTargetValid, GetTimeAcquired)	apache-proto-check-g26	2026-12-15
0x321d50	0x2e9260	CSealUnit::PrivateNotify: callers Notify and DistributeNotify on both sides; its target check (FindTarget, IsTargetValid) is split into the new 0x321bc0	apache-proto-check-g26	2026-12-15
0x3220e0	0x2e9110	CSealUnit::DistributeNotify: only caller Notify on both sides; calls PrivateNotify	apache-proto-check-g26	2026-12-15
0x3222d0	0x2e7810	list<CSealUnit*> constructor: equal bytes (16); its SOCOM 1 callers were inlined, SOCOM 2 calls it from DistributeNotify	apache-proto-check-g26	2026-12-15
0x3222e0	new	list iterator helper of DistributeNotify (newer library)	apache-proto-check-g26	2026-12-15
0x322300	new	list iterator helper of DistributeNotify (newer library)	apache-proto-check-g26	2026-12-15
0x322310	new	list iterator helper of DistributeNotify (newer library)	apache-proto-check-g26	2026-12-15
0x322330	new	list iterator helper of DistributeNotify (newer library)	apache-proto-check-g26	2026-12-15
0x322340	new	list iterator helper of DistributeNotify (newer library)	apache-proto-check-g26	2026-12-15
0x322350	new	list iterator helper of DistributeNotify (newer library)	apache-proto-check-g26	2026-12-15
0x322360	0x2e8dc0	CSealUnit::Notify: 5 caller places agree; 2 of 9 paired calls common	apache-proto-check-g26	2026-12-15
0x322430	new	helper of 0x322570 (newer library)	apache-proto-check-g26	2026-12-15
0x322450	new	helper of 0x322570 (newer library)	apache-proto-check-g26	2026-12-15
0x322470	new	helper of 0x322570 (newer library)	apache-proto-check-g26	2026-12-15
0x322480	new	helper of 0x322570 (newer library)	apache-proto-check-g26	2026-12-15
0x3224a0	new	helper of 0x322570 (newer library)	apache-proto-check-g26	2026-12-15
0x3224d0	new	helper of 0x322570 (newer library)	apache-proto-check-g26	2026-12-15
0x3224f0	new	helper of 0x322570 (newer library)	apache-proto-check-g26	2026-12-15
0x322500	new	helper of 0x322570 (newer library)	apache-proto-check-g26	2026-12-15
0x322530	new	helper of 0x322570 and CSealCtrlAi::PostTick (newer library)	apache-proto-check-g26	2026-12-15
0x322540	new	helper of 0x322570 (newer library)	apache-proto-check-g26	2026-12-15
0x322560	new	helper of 0x322570 (newer library)	apache-proto-check-g26	2026-12-15
0x322570	new	list walk to an indexed member (newer library); callers PlayUnitResponse, GetSealByIndex	apache-proto-check-g26	2026-12-15
0x322770	0x2e95c0	CSealUnit::GetSealByIndex: 4 caller places agree	apache-proto-check-g26	2026-12-15
0x322880	0x2e9650	CSealUnit::IsMemberOfUnit(CZSealBody*, bool): only caller 0x322990, the other overload, on both sides; walks the unit's three member lists	apache-proto-check-g26	2026-12-15
0x322980	new	argument-swapping wrapper of IsMemberOfUnit 0x322990; caller CAiSHostage::Tick	apache-proto-check-g26	2026-12-15
0x322990	0x2e97c0	CSealUnit::IsMemberOfUnit(uint, CZSealBody*, bool): at its places in CSealCtrlAi::AllowCommand, CSealCtrl::AllowCommandHOLDPOS and AllowCommandFOLLOW; finds the unit whose +0x58 equals the first argument in the unit list (0x5c1878) and calls the other overload 0x322880; conflicts with list c's "new"	apache-proto-check-g26	2026-12-15
0x322a00	0x2e99b0	CSealUnit::Revive: 1 caller place agrees; 3 of 9 paired calls common	apache-proto-check-g26	2026-12-15
0x322b50	0x2e9b80	CSealUnit::SealLeaveUnit: 6 caller places agree; 3 of 9 paired calls common	apache-proto-check-g26	2026-12-15
0x322d20	0x2e9db0	CSealUnit::EscorteeJoinUnit: 2 caller places agree; 2 of 5 paired calls common	apache-proto-check-g26	2026-12-15
0x322e10	0x2e9ef0	CSealUnit::SealJoinUnit: 7 caller places agree; 4 of 6 paired calls common	apache-proto-check-g26	2026-12-15
0x322f90	new	CSealUnit's deleting destructor (stores vtable 0x554690, deletes the compass anchor, erases the lists, frees); SOCOM 1 inlined it into UnInit; the tool's UnInit pair is wrong (UnInit is 0x321b20)	apache-proto-check-g26	2026-12-15
0x3231b0	0x2ea030	CSealUnit::CSealUnit: 1 caller place agrees; 5 of 5 paired calls common	apache-proto-check-g26	2026-12-15
0x323290	0x2ea160	CSealUnit::ulist destructor: __sinit_seal_unit.cpp registers it for the unit list on both sides	apache-proto-check-g26	2026-12-15
0x323320	0x2ea200	CSealUnit::AllowCommand: CSealUnit vtable +0xc on both sides	apache-proto-check-g26	2026-12-15
0x3237c0	0x2ea6e0	CSealUnit::CanExtractEscortee: 1 caller place agrees; 2 of 4 paired calls common	apache-proto-check-g26	2026-12-15
0x323be0	new	copies a 0x34-byte record (memcpy); callers 0x2caf40, CSealCtrlAi::OnCommand, AllowCommand	apache-proto-check-g26	2026-12-15
0x323c30	new	activates a support animation (GetAnim, ActivateArg, Activate); caller IssueCommand; the animation part of SOCOM 1's HandleSupport	apache-proto-check-g26	2026-12-15
0x323d00	0x2eabc0	CSealUnit::GetUnitByTeam: 17 caller places agree	apache-proto-check-g26	2026-12-15
0x323d90	0x2eac50	CSealUnit::Create: 2 caller places agree; 4 of 4 paired calls common	apache-proto-check-g26	2026-12-15
0x324020	0x2eae20	erase: 1 caller place agrees; 1 of 1 paired calls common	apache-proto-check-g26	2026-12-15
0x3240e0	0x2eaea0	insert: 2 caller places agree; 4 of 4 paired calls common	apache-proto-check-g26	2026-12-15
0x333650	0x2f81a0	ai::LineTo: 2 caller places agree; 1 of 5 paired calls common	apache-proto-check-g26	2026-12-15
0x3338b0	new	sets the AI line colour statics at 0x5c1bc0..0x5c1bd4 (seal_ailines.cpp data); callers CSealCtrlAi::PostTick, CAiSFollow::Tick	apache-proto-check-g26	2026-12-15
0x344fb0	0x304220	CSnd::GetSubtitles: between PlaySound and SetSubtitles in the sound unit, as in SOCOM 1; UIInitializeOptions calls it at GetSubtitles' place (call 6); the tool's exact pair with GetConfirmVoiceCommands (an equal gp-byte getter) is wrong	apache-proto-check-g26	2026-12-15
0x4b4950	0x2935a0	CSealCtrl::GetMenuState: 8 bytes; its places in OpenPauseMenu, SwitchMapToFullScreen and PlayCamera agree; now emitted among the HUD code	apache-proto-check-g26	2026-12-15
0x54dbd0	0x484ef0	__sinit_seal_unit.cpp: same registrations (CSTable, the unit list)	apache-proto-check-g26	2026-12-15
0x54de40	0x485120	__sinit_seal_ailines.cpp: same registrations (CSTable, __nInit, __wInit, CStack)	apache-proto-check-g26	2026-12-15
removed	0x252aa0	CCompassAnchor::AddColor: inlined four times into the new 0x2889b0	apache-proto-check-g26	2026-12-15
removed	0x252b90	CZSealBody::ActionCommand(uint): 8-byte accessor, inlined; nothing is called at its places	apache-proto-check-g26	2026-12-15
removed	0x252ba0	CZSealBody::ActionCommand(): 8-byte accessor, inlined; nothing is called at its places	apache-proto-check-g26	2026-12-15
removed	0x252bb0	CZSealBody::ActionDisplayOn(bool): 8-byte accessor, inlined	apache-proto-check-g26	2026-12-15
removed	0x252c10	CZSealBody::ActionSelectionMask(): 8-byte accessor, inlined	apache-proto-check-g26	2026-12-15
removed	0x252c70	CZSealBody::ActionDisplayOn(): 8-byte accessor, inlined	apache-proto-check-g26	2026-12-15
removed	0x252c80	CZSealBody::ActionAvailableMask(): 8-byte accessor, inlined	apache-proto-check-g26	2026-12-15
removed	0x255d90	CZSealBody::PostPreTick: the CEntity slot (SOCOM 1 +0x18) is gone	apache-proto-check-g26	2026-12-15
removed	0x25a7c0	IntersectStruct::GetMaxRegionShift: inlined; PostPostTick calls nothing at its place	apache-proto-check-g26	2026-12-15
removed	0x25a800	CZSealBody::GetFollowState: PostTick calls the AI state stack's top 0x32c2e0 at its place	apache-proto-check-g26	2026-12-15
removed	0x25ecf0	compressed_pair constructor: inlined; __sinit_seal.cpp no longer calls it	apache-proto-check-g26	2026-12-15
removed	0x28f120	CSealCtrl::MenuStateIs: inlined (the byte +0x221)	apache-proto-check-g26	2026-12-15
removed	0x28f540	CSealCtrl::UpdateAiVisMap: UpdateAiMapLoc calls nothing at its place	apache-proto-check-g26	2026-12-15
removed	0x290850	CSealCtrl::PerformCollisionActions: its vtable slot (SOCOM 1 +0x7c) is gone	apache-proto-check-g26	2026-12-15
removed	0x2e0c10	CSealUnit::IsTargetSeenByOther: SensorTick calls 0x33d150 at its place, but that is other code (vector maths, no list walk); OnSetTargetVisible calls nothing there	apache-proto-check-g26	2026-12-15
removed	0x2e0d50	list front: inlined; GetLeader calls the new accessors 0x31dcd0/0x31deb0/0x31dec0 at its place	apache-proto-check-g26	2026-12-15
removed	0x2e1170	vector<CAiPath::point>::data: inlined	apache-proto-check-g26	2026-12-15
removed	0x2e4470	compressed_pair::second (194): inlined; IssueCommand and SealJoinUnit call the new 0x31cb80 at its places	apache-proto-check-g26	2026-12-15
removed	0x2e4820	CSealUnit::GetConfirmVoiceCommands: inlined; UIInitializeOptions reads the flag (gp -0x726c) at its place	apache-proto-check-g26	2026-12-15
removed	0x2e4840	GetNodeNameStringFromSRString: only caller ConfirmCommand, which now names its sound through GetCommandName	apache-proto-check-g26	2026-12-15
removed	0x2e4a60	GetWeaponNameStringFromSRString: only caller ConfirmCommand, reworked	apache-proto-check-g26	2026-12-15
removed	0x2e4cb0	GetSoundNameStringFromCmd: only caller ConfirmCommand, reworked	apache-proto-check-g26	2026-12-15
removed	0x2e5090	GetUnitNameStringFromUnitNum: callers only ConfirmCommand and GetSoundNameStringFromCmd	apache-proto-check-g26	2026-12-15
removed	0x2e5790	CSealUnit::HandleSupport: inlined into IssueCommand (SetExtractValve, GetRegionTypeContainer at its place); its animation part is the new 0x323c30	apache-proto-check-g26	2026-12-15
removed	0x2e8d40	list_imp<FT_COMMAND> destructor: inlined	apache-proto-check-g26	2026-12-15
removed	0x2ea8f0	can_run_anim: only caller HandleSupport, removed	apache-proto-check-g26	2026-12-15
removed	0x2ead70	list_deleter<FT_COMMAND>::erase: inlined	apache-proto-check-g26	2026-12-15
removed	0x2eafe0	compressed_pair::first: inlined	apache-proto-check-g26	2026-12-15
removed	0x2eaff0	compressed_pair::second (254): inlined	apache-proto-check-g26	2026-12-15
removed	0x2eb000	compressed_pair constructor: inlined	apache-proto-check-g26	2026-12-15
removed	0x2f8030	ai::DrawLine: its only caller CTurret::Tick no longer calls it	apache-proto-check-g26	2026-12-15
```

## New and removed

- **Really new.**
  - `CSealStats`: four counter adders, the scoring functions and the team score update (see above).
  - `CZSealBody`:
    - the compass colour set-up 0x2889b0;
    - state helpers split out of `Tick`, `PreTick`, `UpdateStance` and `OnActionButton` (0x288ed0,
      0x2894e0, 0x296690, 0x28b6a0, 0x28b980, 0x28bb10);
    - the throw-path check 0x28e770;
    - the movement steps 0x291500..0x292e60;
    - small constructor and destructor helpers (0x2973a0, 0x298650, 0x2986c0).
  - `CSealCtrl`:
    - the fire-mode and button helpers 0x2d0040, 0x2d0160;
    - two inline helpers of `PostTick` (0x2d27c0, 0x2d2880);
    - the flag toggle 0x2d3910.
  - `CSealUnit`:
    - the member-list walkers 0x31ca20 and 0x31cb80, and the newer library's list helpers;
    - the deleting destructor 0x322f90 and the `PlayRemoteMsg` wrapper 0x31d1a0;
    - the follow and formation code 0x320410, 0x3205e0;
    - the breach-member copies 0x3209a0, 0x3209c0 and the target check 0x321bc0;
    - the `IsMemberOfUnit` wrapper 0x322980;
    - 0x31f6b0, 0x31f920, 0x31f9e0, 0x323be0, 0x323c30, and the HUD hook 0x31fc20.
  - `seal_ailines.cpp`: 0x3338b0.
- **Really removed.**
  - `CCompassAnchor::AddColor`: inlined into 0x2889b0.
  - The `ActionCommand` / `ActionDisplayOn` / mask accessors and `MenuStateIs`: inlined.
  - `PostPreTick` and `PerformCollisionActions`: their vtable slots are gone.
  - `GetMaxRegionShift`, `GetFollowState` and `UpdateAiVisMap`: inlined or gone. `GetFollowState`'s
    place now calls the AI state stack.
  - `IsTargetSeenByOther`: gone with the visibility rework.
  - `HandleSupport`, `can_run_anim` and `ConfirmCommand`'s four string helpers.
  - `GetConfirmVoiceCommands`: inlined.
  - `ai::DrawLine`: its only caller no longer calls it.
  - Library helpers inlined by the newer library: `compressed_pair` members, `list` front/erase and
    destructors, `vector::data`.

## Still unsure

- **0x31dcf0 / 0x2e0d60** (exact): `compressed_pair_imp<...>::second` (the 158-character name).
  - The bytes are equal: `jr ra; move v0,a0`.
  - SOCOM 2 calls it from `GetTail`, `GetLeader`, `DistributeNotify` and 0x322570. SOCOM 1's callers
    do not call it at the same places, so the template argument cannot be confirmed.
- **0x31dee0 / 0x17b190** (exact): `list_deleter::tail`, 8 bytes.
  - SOCOM 2's copy is called only by `GetLeader`, among its other new accessors (0x31deb0..0x31df00).
  - SOCOM 1's 0x17b190 is a shared copy with callers in many units.
  - 0x31dee0 is probably a local copy, and 0x17b190's real partner may be another function.
- **0x31fb20 = 0x2e45b0** (`ConfirmCommand`, settled): a reworked pair, a best guess with good
  context.
  - Both follow `GetUnitLeaderHandle`, test the confirm-voice flag first and call
    `GetUnitLeaderHandle`, then play a sound found with `GetSoundByName`.
  - SOCOM 2's flag (gp -0x726c) is the one that `UIInitializeOptions` reads where SOCOM 1 called
    `GetConfirmVoiceCommands`.
  - The body was rewritten: 248 bytes, against 624 bytes plus four helpers.
- **0x28a5b0** (new): the name "team score update" is a guess.

## Conflicts

- **0x322990.** List c (`zSeal-c.md`) settled it `new`; this note settles it as 0x2e97c0
  `CSealUnit::IsMemberOfUnit(unsigned int, CZSealBody*, bool)`. The evidence:
  - it stands at that function's call places in `CSealCtrlAi::AllowCommand`,
    `CSealCtrl::AllowCommandHOLDPOS` and `CSealCtrl::AllowCommandFOLLOW`, its only callers on both
    sides (plus the new wrapper 0x322980);
  - it does the same work as SOCOM 1's: it finds the unit whose +0x58 equals the first argument in the
    unit list (SOCOM 2 0x5c1878, SOCOM 1 0x521de0) and calls the other overload;
  - that overload, 0x322880 = 0x2e9650 `IsMemberOfUnit(CZSealBody*, bool)`, has no other caller on
    either side.

  List c's own description of the row matches SOCOM 1's function. Both rows reach the merge with
  different keys (0x322990/new and 0x322990/0x2e97c0); keep this one and drop list c's.

No other row of this block is settled differently in `settled-pairs.tsv` or in lists a to c.

## Open questions

- **File-name strings.** The only one is "seal.cpp". `CreateHostageAnchor`, `CCompass::DeleteAnchor`,
  `CCompass::CreateAnchor` and `~CZSealBody` use it on both sides, which confirms the compass code in
  `seal.cpp`. There are no strings for `seal_unit.cpp`, `seal_control.cpp`, `seal_ctrl.cpp` or
  `seal_ailines.cpp`.
- **seal_ctrl.cpp / seal_control.cpp boundary.** The list's ranges overlap: `seal_ctrl.cpp` is
  0x2cd880-0x2ce2a0 and `seal_control.cpp` starts at 0x2cdbd0.
  - The `seal_control.cpp` start comes from the equal-byte `CPnt3D::operator+` / `operator*` copies
    (0x2cdbd0, 0x2cdc20). They are weak copies emitted at their first user. In SOCOM 1 that was
    `CSealCtrl::PostTick` in `seal_control.cpp`; in SOCOM 2 it is `PerturbAimVector`, inside
    `seal_ctrl.cpp`'s run.
  - By order, `seal_ctrl.cpp` ends with `StopRumbler` 0x2ce2a0 and `seal_control.cpp` starts with
    `SetLowRumbleTime` 0x2ce300, as in SOCOM 1 (0x28f8e0 / 0x28f940).
  - The copies, and `Cross` 0x2cdc70 just after them, sit in the `seal_ctrl.cpp` run.
- **0x344fb0.** It belongs to the sound unit (`CSnd::GetSubtitles`), not to `seal_unit.cpp`. Drop that
  single-address range.
- **0x4b4950 `GetMenuState`.** It sits among the HUD code, far from `seal_control.cpp`, probably as a
  copy of an inline accessor emitted by its first user. Its unit is left to stage 4.
- **Unplaced new rows.** By order and use:
  - 0x2894e0 belongs in `seal.cpp`, among the `CZSealBody` functions; `PreTick` calls it.
  - 0x2d27c0 and 0x2d2880 belong in `seal_control.cpp`. They are inline helpers of `PostTick`, beside
    the `CMatrix::Rotate` copy 0x2d2800 and list c's 0x2d2900 / 0x2d2920.
  - 0x31deb0..0x31df00, 0x31f920, 0x322880 and 0x322980 belong in `seal_unit.cpp`.
  - 0x3338b0 belongs in `seal_ailines.cpp`: it writes the statics at 0x5c1bc0..0x5c1bd4, which are
    part of the block that `__sinit_seal_ailines.cpp` sets up.

## Hints for other checkers

- **zSound.** 0x344fb0 is `CSnd::GetSubtitles` 0x304220, which the map has as `removed`:
  - it sits between `PlaySound` (0x344f60) and `SetSubtitles` (0x344fc0), as in SOCOM 1;
  - `UIInitializeOptions` calls it at `GetSubtitles`' place (call 6).

  It is settled in this block because the row sits in this list's range. Do not settle 0x304220 as
  removed.
- **0x31bd30** (new, just before this list's range): a second wrapper of `PlayRemoteMsg` 0x31ccb0, at
  `PlayRemoteMsg`'s place in `IssueCommand`. It belongs with `seal_unit.cpp`.
- **0x2896c0 / 0x29c560** (`SetBodyDamage`, unsure, the list of SOCOM 1's owner): doubtful.
  `IncrementalUpdateRemoteSeal` calls it once where SOCOM 1 called six part setters, `SetRLegDamage`
  to `SetBodyDamage`. List e's draft also calls the pair wrong (a new state byte at +0xf7e).
- **0x323d50 / 0x2e0830** (`CRemoteCtrl::GetRemoteAiState`, unsure): plausible. It stands in a
  changed block of `AllowCommandHOLDPOS`, and SOCOM 1's matching block calls it.
- **0x33d150** (list a, new): it stands at `IsTargetSeenByOther`'s place in `CSealCtrl::SensorTick`,
  but its body is other code. List a's verdict stands.
- **CSealCtrl's later slots.** OnCommand +0x84 (SOCOM 1 +0x88), CreepTick +0x88, SlideTick +0x8c,
  NotifyTargetDown +0xa0 (SOCOM 1 +0x94), UpdateViewCone +0xa8, OnSetTargetVisible +0xac, SetTarget
  +0xb0 (SOCOM 1 +0xa0). The new slots are 0x22c3e0, 0x22c400, 0x22c420, 0x2aa560 and 0x22c440.
- **The DiIntersect pool.** SOCOM 2's `__sinit_seal.cpp` still constructs and registers 50
  `zdb::DiIntersect` objects (0x5bcd10..0x5bdf70), as SOCOM 1's does (0x51ea30..0x51fc90). The pool that
  moved into `ai_target`'s unit is another one.
- **Older hints.** These agree with the map or were confirmed here:
  - 0x2e4230 is `GetReticuleDi`, not `IsReady`;
  - 0x1c66f0 is the `CAiPath` constructor;
  - 0x2b4ea0 is the `BaseAnim` wrapper: SOCOM 2 calls it at `BaseAnim`'s places in `HandleSliding`;
  - 0x28a090 / 0x28a0a0 are the `CurrentPickup`s, and `IncrTimesSeen` is 0x28a9e0;
  - the `CSealStats` layout is 16-bit counters in 0x48 bytes.

  The others (0x2a00b0, 0x29ff60, 0x2a2970, 0x2b45e0, ReadMotionRdr, 0x3b16d0, 0x34b830, 0x172d20,
  `ComputeVisibility` 0x2bfe90) are outside this list and were not checked.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 3 | 3 | 0 |
| deviating | 133 | 132 | 1 (0x322f90, the new destructor for `UnInit`) |
| unsure | 10 | 8 | 2 (0x28a960 for `IncrTimesSeen`, 0x31f9d0 for `compressed_pair::second`) |
| new | 96 | 84 | 12 missed pairs: 0x28a090, 0x28a0a0, 0x28a9e0, 0x291e90, 0x2ce3d0, 0x2ce4f0, 0x31fb20, 0x3202c0, 0x3215f0, 0x321910, 0x321b20, 0x322880 |
| removed | 41 | 30 | 11 missed pairs: `CurrentPickupSecondary`, `CurrentPickup`, `HandleSliding`, `GetZoomIncrement`, `TriggerPowerReset`, `ConfirmCommand`, `SetFormation`, `InitalizeSealUnit`, `CreateMultiPlayerUnits`, both `IsMemberOfUnit`s |

The 9 unplaced new rows are all really new (0x31f8e0 was settled by `apache-proto-check-g10`).

- **Sample.** 15 sampled rows, all right: 11 below the line and 4 above.
- **Cross-check.** All 213 committed pairs in the owner ranges were compared by caller places, loaded
  addresses (vtables, registrations) and paired calls:
  - 146 in the uncertain rows: 143 right, 3 wrong (0x28a960, 0x31f9d0, 0x322f90);
  - 58 others at 0.70 and above: 54 right, 2 wrong (0x2ce3b0, 0x344fb0), 2 left unsure (0x31dcf0,
    0x31dee0);
  - 9 others below 0.70:
    - 5 were settled earlier and agree (0x28a900, 0x28a940, 0x28b050, 0x2d2800, 0x323e80);
    - 2 are wrong `unsure` pairs: 0x2d2900, corrected by list c, and 0x322990, see Conflicts;
    - 2 belong to other lists (0x2896c0 doubtful, 0x323d50 plausible).
- **The known faults, as seen here.**
  - One place off among equal accessors after a field shift: 0x2ce3b0.
  - Equal small getters of another unit: 0x344fb0, which also produced a wrong owner range.
  - A split, where the new destructor was paired instead of the caller: 0x322f90 and `UnInit`.
  - Weak copies placed by their old owner: the `CPnt3D` operators set the start of
    `seal_control.cpp`.
  - The static initialisers and the wrapper-or-body case of `PlayRemoteMsg` were paired right.
- **What the tool missed most.** Functions whose bodies changed beyond its reach but whose call places
  did not change:
  - `CSealUnit`'s unit builders and `UnInit`, shrunk by out-of-line calls;
  - `HandleSliding`;
  - the `CSealStats` adders, which differ only in their field offsets;
  - accessors whose fields moved.
