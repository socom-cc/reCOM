# Stage 4: gamez/zWeapon

Files: `src/gamez/zWeapon/zweapon.h`, `zwep_projectilelist.h`, `zwep_explosive.cpp`,
`zwep_ftsweapon.cpp`, `zwep_projectile.cpp`, `zwep_projectilelist.cpp`, `zwep_weapon.cpp`
(`zwep_ammo.cpp`, `zwep_ammolist.cpp`, `zwep_global.cpp`, `zwep_weaponlist.cpp`: exact rows only).
Map rows: 197 exact, 93 deviating, 29 new, 1 removed (`notes/zWeapon.md`). Worker
`socom-release-stage4-w19`, 2026-12-03.

Second agent: `socom-release-stage4-check-k19`, 2026-12-03: matches the release; the layouts and every bit of the projectile bit field confirmed against the port compiler's own masks, all 50 unchanged-mark rows diffed, the 29 new functions read; the note's lists of owed call sites completed.

Method: both executables' instructions side by side (the objdump listings of
`build/release/stage4-check-k8/`), callees and data through `function-map.tsv` and
`data-map.tsv`; a normalised diff of every deviating pair, then the differing places read in
full; the new functions from the release alone. Ghidra (read-only) for the prototype's struct
layouts. Addresses without a tag are the prototype's.

## Layouts

### CTargetMods (76 -> 84 bytes)

| prototype | release | member | evidence |
|---|---|---|---|
| - | +0x4c | `s32 m_kick_count` (new; guess: the name) | constructor `sw a1(3),76` 0x32ea7c; "KC(%d)" in ZWepReader::Read through 0x32ead0; CZKit::Recoil reads it through 0x32eaf0 (all release) |
| - | +0x50 | `f32 m_kick_end_scale` (new; guess: the name) | constructor 1.0 at 0x32ea84; "KES(%d)" through 0x32eac0; Recoil through 0x32eae0 (release) |

### CZFTSWeapon (460 -> 484 bytes)

`targetmods[3]` at +0xb0 is 3 x 84 (the constructor's loop strides 84, 0x32f1d0; TargetMods
0x32ea90 (release)), so every later member is 24 further; `operator new(484)` in ZWepReader::Read.

| prototype | release | member | evidence |
|---|---|---|---|
| +0xb0..+0x193 | +0xb0..+0x1ab | `targetmods[3]` | above |
| +0x194..+0x1c8 | +0x1ac..+0x1e0 | `m_rumblehigh_enable` .. `m_zoommode` (every member after the array) | constructor 0x32f208..0x32f234, the rumble / accuracy / zoom accessors, `m_type` read at +0x1d4 by DoMiss and Read (`changed-layouts.tsv`) |

### CZProjectile (168 -> 184 bytes)

The bit field word at +4 gains a bit at 3 (the later four move one on), a 7-bit index, the old
`bool m_remove_ASAP` as a bit, and a freeze bit; two pointers and a float are new.

| prototype | release | member | evidence |
|---|---|---|---|
| bit 3..6 of +4 | bit 4..7 | `m_useflyout`, `m_lastHitWasPerson`, `m_lastHitWasVolumetric`, `m_echo` | SetProjectile bit 4 (0x333f24), HandleImpact bit 5 (0x331c8c), constructor bit 7 (0x3343d8) (release) |
| - | bit 3 of +4 | `m_animfired` (new; guess: the name) | 0x3304b0 sets it; tested where the prototype tested `m_shooterID == 0` (SetProjectileState 0x3308c8, HandleTimers, DoMiss, HandleBounce, the PostTicks) and by ReportGrenadeStatus |
| - | bits 0..6 of +5 | `m_hitindex : 7` (new; guess: the name) | HandleDelayedDetonate clears it (0x331980); BlastLOSTest, HandleProximityHit and CZProjectile::PostTick advance it |
| +0xa0 (bool) | bit 7 of +5 | `m_remove_ASAP` | SetProjectile clears it (0x334108), HandleTimers sets it (0x332ba4), NetRemoveProjectile (0x334ec4) |
| - | bit 0 of +6 | `m_frozen` (new; guess: the name) | FreezeAll 0x3354a0 sets it; SetProjectile / PreFireProjectile clear it |
| - | +0x28 | `zdb::DiIntersect* m_los_di` (new; guess: the name) | BlastLOSTest takes a direct-fire DI into it (0x33146c), released by BlastLOSTest, Cleanup and ~PlacedExplosive |
| - | +0x2c | `s32 m_los_di_handle` (new) | constructor -1 (0x334408) |
| +0x28..+0x6b | +0x30..+0x73 | `m_animinstance`, `m_startpos`, `m_framestartpos`, `m_frameendpos`, `m_vel`, `m_lastPlayerHitPos` (+8) | constructor, destructor (0x334238), Reset, SetProjectile |
| - | +0x70 | `zdb::CNode* m_lastHitNode` (new; guess: the name) | HandleImpact 0x331c74..0x331c88 |
| - | +0x74 | `zdb::CNode* m_restNode` (new; guess: the name) | HandleBounce 0x3323d0 writes it, PreTick 0x333594 walks it |
| +0x68 | +0x78 | `m_lastVolumetricHit` | read nowhere in either executable: its place after the two new members is a guess |
| +0x74..+0x7f | +0x84..+0x8f | `m_time`, `m_removaltime`, `m_currange` (+16) | Reset 0x3307a0, SetProjectile 0x333fd4, AcquireProjectile |
| - | +0x90 | `f32 m_nohit_time` (new; guess: the name) | PreTick counts it down (0x3338f0); HandleIntersections takes no hit while it is above 0 (0x332cd0); cleared by the constructor, Reset, SetProjectile; no other writer found |
| +0x80..+0x9f | +0x94..+0xb3 | `m_heading` .. `m_tracer_count` (+20) | DoMiss, PreTick, FireValidityCheck (`m_object_index` +0xa8), SetModelOrientation (+0xac, +0xb0) |
| +0xa4 | +0xb4 | `m_lastVolumetricMaterial` | read nowhere; the last word (184 = the array stride in AcquireProjectile and Init, PlacedExplosive's first member at +0xb8) |

`PROJECTILE_STATE` gains a value 5 between DETONATION_TO_BE_HANDLED and WAS_DETONATED:
`PROJECTILE_DETONATING` (guess: the name; HandleDelayedDetonate sets it, 0x331714). WAS_DETONATED
is 6 (WasDetonated 0x330894), TO_BE_REMOVED 7 (the PostTicks 0x333074, 0x32e62c). The source uses
the names, so the enum alone renumbers it; the two places with numbers (UpdateGrenade,
NetRemoveProjectile) take the release's.

### PlacedExplosive (172 -> 272 bytes)

| prototype | release | member | evidence |
|---|---|---|---|
| +0xa8, +0xa9 | +0xb8, +0xb9 | `m_detonate`, `m_remote` (+16) | RemoteDetonate 0x32e878, PostTick, GetNumRemoteExplosives |
| - | +0xbc | `zdb::CNode* m_attach_node` (new; guess: the name) | 0x32e400 stores it; PostTick 0x32e5e8 |
| - | +0xc0 | `zdb::CNode* m_placed_on` (new; guess: the name) | 0x32e430 stores it; PostTick 0x32e564 |
| - | +0xd0 | `CMatrix m_attach_matrix` (new; 16-aligned, the compiler pads +0xc4..+0xcf) | 0x32e400 copies a matrix there (identity without one); the constructor's two sceVu0UnitMatrix (the member's constructor, then the body) |

`operator new(272)` before the constructor in CZKit's placing (0x2b5ae0 (release)).

### CZAmmoPickupInstance (36 -> 40 bytes, `zseal.h`)

| prototype | release | member | evidence |
|---|---|---|---|
| - | +0x24 | `CZAnim* m_drop_anim` (new; guess: the name) | the box's running "drop_item" animation instance: DropAmmo activates the static `CZAnim *` 0x48ddf4 (looked up by "drop_item", 0x46b298, stored at 0x29fc34) with `ActivateArg(1, 3, pickup->m_node, 0)` and stores the instance through 0x336e80 (0x29a444..0x29a48c); CPickup::Destroy reads it (0x25100c) and stops it after the node left its parent (0x2510b4); the constructor clears it (0x33737c); `new(40)` at the three building sites |

GCC lays all five out as the executables do (no base class or a vptr at +0 on both sides; the
vectors are 12 bytes; CMatrix 16-aligned).

## Deviating

Source unchanged (the layouts; marks say which member moved): 33 rows, among them the CZFTSWeapon
rumble, accuracy and zoom accessors, TargetMods, IsInRange, SetAnimInstance, SetVelW,
FireValidityCheck, HandleShotgunImpact, WasDetonated (the enum), GetNumRemoteExplosives,
AcquireProjectile, the list's PreTick, GetNextFreeProjectile and Init (stride 184), CZWeapon::PreTick
(CZNetGame::m_game_type +0xe9, zNetwork's layout), CZWeapon::Fire(CZProjectile &). Compiler only (2):
AcquireFlyout, SetTarget_DilateUponMovement (the square root inline). Allocation line tags only
(15, `zwep_weapon.cpp` 652..1530 and `zweapon.h` 1826..1828 renumbered, the prototype's in a
comment).

The others:

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x32e960 | 0x315710 | `PlacedExplosive::PlacedExplosive` | the new members: no attach / placed-on node, the identity matrix | so |
| 0x32e880 | 0x315660 | `PlacedExplosive::~PlacedExplosive` | each DI released only when set; `m_los_di` goes back too | so |
| 0x32e440 | 0x315420 | `PlacedExplosive::PreTick` | nothing for a frozen charge to be removed; the blast's proximity test only with a DI, which keeps only nodes with an extension (`m_NodeExOnly = 1`, 0x32e4b0); detonating and not frozen: BlastLOSTest | so |
| 0x32e540 | 0x315490 | `PlacedExplosive::PostTick` | a C4 / claymore in the flyout state whose placed-on node or a parent is inactive detonates; an attached charge takes its node's world matrix (copy, BuildMTW, SetMatrix); frozen + remove-asap ends as removed; detonating: HandleProximityHit (skipped when frozen) until done, then was-detonated (removed with remove-asap), forced | so |
| 0x32ea20 | 0x3157a0 | `CTargetMods::CTargetMods` | `m_kick_count` 3, `m_kick_end_scale` 1.0 | so |
| 0x3306b0 | 0x317190 | `CZProjectile::Reset` | `m_animfired` and `m_nohit_time` cleared too | so |
| 0x3308a0 | 0x317360 | `SetProjectileState` | `m_animfired` where `m_shooterID == 0` was | so |
| 0x3308f0 | 0x3173b0 | `UpdateGrenade` | nothing without weapon and ammo; states 3..7 stay | so |
| 0x330a60 | 0x3174f0 | `ReportGrenadeStatus` | not for a scripted projectile | so |
| 0x330d80 | 0x317800 | `GetDamage(const CPnt3D *, float)` | the distance falloff only for impact damage above 0 (read first); sqrt inline | so |
| 0x3316f0 | 0x317df0 | `HandleDelayedDetonate` | HandleDetonateExplosion inline: with a DI the ground mark, then the detonating state with the hit index 0; the state set directly (start and end) | so |
| 0x331a10 | 0x3180d0 | `Cleanup` | `ClearTimer(NULL)`; `m_los_di` released | so |
| 0x331ba0 | 0x318230 | `HandleImpact` | a person hit is taken by the top node under the world, kept in `m_lastHitNode`: a repeat hit leaves no mark, AI event or hit anims (the extension still hears it, on the top node); the hit anim gets that node; grenade-launcher ammo: the next material's anim in a liquid, and returns 1 before the range cut | so |
| 0x3321c0 | 0x318750 | `HandleBounce` | pass-through step 0.0001 x velocity (was 0.1); `m_restNode` set off a non-person node; the hit anim after the reflection, only above speed 10; rest below 8 (was 5), state through the inline SetProjectileState with `m_animfired`; the end 0.4 off the surface at the hit (no travel added) | so |
| 0x3326a0 | 0x318c30 | `DoHit` | the GL smoke grenade (178) bounces | so |
| 0x3327f0 | 0x318d70 | `DoMiss` | `m_animfired`; sqrt inline | so |
| 0x332a10 | 0x318f90 | `HandleTimers` | network: nothing for a projectile neither the player's nor scripted; the finished case sets to-be-removed (local or scripted) and returns 0 (was 1): it never returns 1 now | so |
| 0x332c80 | 0x319190 | `HandleIntersections` | nothing without a DI; no hit while `m_nohit_time` > 0; GL smoke bounces | so |
| 0x333070 | 0x319540 | `CZProjectile::PostTick` | frozen + remove-asap ends as removed; no grenade report for a scripted one; detonating: one proximity hit per tick (HandleProximityHit's body inline, 0x333148..0x3331ec), then was-detonated or removed; was-detonated: removed with remove-asap or a run-out removal time (local or scripted), then the normal path; DI NULL tests | so |
| 0x333540 | 0x319850 | `CZProjectile::PreTick` | frozen + remove-asap: nothing; a resting projectile whose rest node or a parent is inactive flies again; returns in states 4 and 7; detonating: BlastLOSTest unless frozen; DI NULL tests; `m_NodeExOnly` on the blast; the state set directly; `m_nohit_time` counted down | so |
| 0x333990 | 0x319b60 | `SetModelOrientation` | a launched grenade (type 170) takes the turn too; sqrt inline | so |
| 0x333de0 | 0x319f90 | `PreFireProjectile` | `m_remove_ASAP` a bit; `m_frozen` cleared | so |
| 0x333e70 | 0x319ff0 | `SetProjectile` | tracers for all but pistols, sniper rifles, MP5SD and the silenced M4A1 (was: ids from 30); the new members cleared | so |
| 0x3341e0, 0x3342a0 | 0x31a2e0, 0x31a3a0 | `~CZProjectile`, `CZProjectile` | `m_los_di` cleared; the new members set | so |
| 0x334a00, 0x334b00 | 0x31a690, 0x31a770 | `GetNextIndirectFireDI`, `GetNextDirectFireDI` | the DI handed out gets `m_NodeExOnly = 0` (0x334a6c, 0x334b6c); the indirect bound test reads `m_indirect_firstfree` (the prototype read the direct one's) | so |
| 0x334c70 | 0x31a8c0 | `RemoveExplosive` | the weapon's GetName before the pickup goes (compiled-out debug output) | so |
| 0x334d00, 0x334e80 | 0x31a950, 0x31aae0 | `RemoveProjectile`, `NetRemoveProjectile` | no dynamic_cast to PlacedExplosive (compared by address); GetName; NetRemove: states 3..6 | so |
| 0x334f90 | 0x31ac00 | the list's `PostTick` | GetName before a finished explosive goes | so |
| 0x335570 | 0x31b110 | `Clear(int)` | GetName; each live projectile `SetProjectileState(TO_BE_REMOVED, false)` before its report | so |
| 0x335720 | 0x31b2a0 | `Clear()` | every placed explosive goes (was: in a network game only the local ones); GetName | so |
| 0x335d80 | 0x31b920 | `ZWepReader::Read` | "KC(%d)" (int) and "KES(%d)" (float) per stance after "FRKRD(%d)"; new(484) | so |
| 0x3373c0 | 0x31c9b0 | `CZWeapon::ClearTimer` | a new argument, the timer: cleared only when NULL or the registered one | `ClearTimer(float *timer = NULL)` (guess: the type; the default keeps zSeal compiling) |
| 0x337450 | 0x31ca20 | `AI_PARAMS::SetDefaults` | grenades 100..550 (was 150); heavy weapons 150..800, hard minimum; other categories 50..1000 (was: untouched) | so |
| 0x3375b0 | 0x31cb50 | `AI_PARAMS::GetAccuracy` | a body (was `return 1.0`): 0 at range <= 0; below the minimum 0 (hard) or range / min; 1.0 to the maximum and below twice it; then 0 | so |
| 0x3377d0 | 0x31ccd0 | `CZWeapon::Init` | the flyouts first; CZAR::Open's new argument (default) | so |
| 0x337e70 | 0x31d360 | `CZMarkList::AddNewMark` | a blood mark only when the hit node is not a dead seal (new `CZSealBody::CanMarkNode`, 0x2a97a0) | CanMarkNode's body inline (`GetSeal`, `m_isAlive`) until zSeal has it. Done with zSeal (2026-12-10): zwep_weapon.cpp:CZMarkList::AddNewMark. |
| 0x338a20, 0x338b50 | 0x31df00, 0x31e020 | `GetWeaponVUIName`, `GetWeaponUIName` | 171 is HE ("H E Two", "HE II"; was the frag names); the new 175 frag ("Frag Two", "Frag II"); 152 "Satchel"; VUI 126 "H E" | so |
| 0x338c80 | 0x31e140 | `GetWeaponName` | 253: "falling damage" | so |
| 0x339660 | 0x31eaf0 | `IsLegalAmmo` | false for NULL | so |

## New and removed functions

| release | name | what |
|---|---|---|
| 0x32e400 | `PlacedExplosive::SetAttachNode(CNode *, const CMatrix *)` (guess, sheet -2 row 420) | node and relative matrix (identity without one) |
| 0x32e430 | `PlacedExplosive::SetPlacedOnNode(CNode *)` (guess, row 421) | the node it was placed on |
| 0x32eac0, 0x32ead0, 0x32eae0, 0x32eaf0 | `CTargetMods::SetKickEndScale`, `SetKickCount`, `GetKickEndScale`, `GetKickCount` (guesses, rows 422-425) | the two new members |
| 0x32eb20 | `CZFTSWeapon::IsGrenadeLauncherGrenade()` (guess, row 426) | ids 176-179 |
| 0x32ef20 | `CTargetMods::GetFireDilation() const` (the user's decision, row 210) | `m_target_dilateuponfire` |
| 0x3304b0 | `CZProjectile::SetAnimFired(bool)` (guess, row 427) | `m_animfired` |
| 0x3304d0, 0x3305c0, 0x330620 | `CZProjectile::SetLaunch(pos, vel)`, `SetPos(pos)`, `SetPosStill(pos)` (guesses, rows 428-430) | the frame end and start and the node at pos; SetLaunch then SetVelW's work, SetPosStill a zero velocity (pos read before its NULL test, as the release) |
| 0x331280 | `PlacedExplosive::HandleProximityHit()` (the user's decision, row 211) | without the two DIs: done; else the hit at the index heard by its node's extension when InBlastRadius passes (a character node's first child takes it); the index on |
| 0x331340 | `CZProjectile::BlastLOSTest()` (the user's decision, row 212) | from the index, the next hit whose extension is new in the list: a direct-fire line test from the blast to its box centre (characters included); none left: the DI back, true |
| 0x331550 | `CZProjectile::InBlastRadius(DiIntersect *)` (the user's decision, row 213) | radius^2 scaled by each material's penetration along the line; a stopper (< 0.0001) or a target past it: false |
| 0x334440 | `CZProjectileList::GetNumActiveExplosives(int)` (guess, row 431) | the owner's placed and live grenades / explosives / launched grenades; -1 without arrays (and, quirk, when no slot was ever used) |
| 0x334620 | `CZProjectileList::Dump()` (guess, row 432) | GetName over both lists (output compiled out) |
| 0x334730 | `CZProjectileList::RemoveSatchels(const CPnt3D *, float)` (guess, row 433) | placed satchels (152) within the radius removed |
| 0x3354a0 | `CZProjectileList::FreezeAll()` (the user's decision, row 214) | `m_frozen` on every placed and used projectile |
| 0x336e70 .. 0x337320 | `CZAmmoPickupInstance::GetDropAnim`, `SetDropAnim` (guesses; the sheet's rows 434 / 435 propose GetOwner / SetOwner, but the member is the drop animation instance), `ClearEntry`, `GetNumEntries`, `GetEntry`, `SetEntry` (guesses, rows 436-439); `Compact`, `AddEntry`, the constructor (the user's decisions, rows 215-217) | the record's members; ClearEntry / GetEntry / SetEntry bound i by the entries with a count and let i equal it pass (quirk kept) |
| 0x3373a0 | `CZWeapon::RemoveSatchels(const CPnt3D *, float)` (guess, row 440) | the list's RemoveSatchels (a jump) |

Removed: `CZProjectile::HandleDetonateExplosion` (0x317cd0): inline in HandleDelayedDetonate; its
loop became the per-tick hits. Its fence stays with the removed mark; the declaration is gone.

## Statics

| release | prototype | what | where |
|---|---|---|---|
| 0x470e50, 0x470e58 | - | "KC(%d)", "KES(%d)" (new) | marks in ZWepReader::Read |
| 0x471018, 0x471048, 0x4710c0, 0x4710f0 | - | "H E", "H E Two", "HE II", "falling damage" (new) | the name functions' marks |
| 0x4710a8, 0x4710e8 | 0x45a2b8, 0x45a378 | "HE", "C4" (deviating: copies) | GetWeaponUIName's mark |
| - | 0x45a320 | "Satchel Charge" (removed) | GetWeaponVUIName's mark |
| 0x471088 | - | "Satchel" (the 152 case of GetWeaponVUIName 0x338b38 and GetWeaponUIName 0x338c68 (release); it replaces "Satchel Charge"; the data map has no row for it) | an address comment at the string in both functions, no mark |
| - | 0x459d20, 0x459d38 | `__RTTI__12CZProjectile`, `__RTTI__15PlacedExplosive` (removed: only the two dropped dynamic_casts used them) | RemoveProjectile's mark |

## Touched outside the module

- `src/gamez/zSeal/zseal.h` (zSeal, not worked): CZAmmoPickupInstance gains `m_drop_anim` (+0x24,
  with a `release:` member comment) and the declarations of its nine new members, which this
  module defines (`zwep_projectilelist.cpp`). The three `new CZAmmoPickupInstance` sites
  (`seal_env.cpp` x2, `zfts/fts_mission.cpp`) compile unchanged and now run the constructor, as
  the release. Done with zSeal (2026-12-10): zseal.h:CZAmmoPickupInstance.
- `src/gamez/zEntity/pickup_main.cpp` (zEntity, checked: its waiting lines finished):
  CPickup::Destroy reads the anim through GetDropAnim before the delete and stops it after the
  node left its parent; CleanupAmmoPickup calls Compact and GetNumEntries (were written
  inline); the two marks no longer wait. `docs/release/notes/stage4-zEntity.md` and
  `stage4-zIntersect.md`: their zWeapon lines marked done.

## Other modules must follow

- **gamez/zSeal**: CZKit::Recoil calls GetFireDilation, GetKickCount, GetKickEndScale
  (0x2bb258..0x2bb384 (release)); WillFireWeapon calls GetNumActiveExplosives;
  FindNextGrenadeLauncherAmmo calls IsGrenadeLauncherGrenade; HandleRemotePlaceExplosive builds a
  272-byte PlacedExplosive and calls SetAttachNode and SetPlacedOnNode; the CAiSGrenade throw
  callbacks (0x264250, 0x2643a0, 0x264440, 0x2644e0 (release)) call SetLaunch / SetPos /
  SetPosStill; the CZAmmoPickupInstance members (release callers): DropAmmo (0x29a120: the
  constructor, GetNumEntries, GetEntry, SetDropAnim), HandlePickupAck (0x298470: GetEntry and
  ClearEntry, eight pairs), CheckForAmmoPickups (0x298900: GetNumEntries, GetEntry),
  CreateNetAmmoPickup (0x298d40: the constructor, AddEntry, GetNumEntries, GetEntry),
  FillNetworkAmmoPickupValues (0x299250: GetNumEntries, GetEntry), CZKit::PickupAmmo (GetEntry,
  SetEntry, GetNumEntries), CZKit::FillAmmoPickupInstance (AddEntry), `ai::find_closest_ammo`
  (0x2fe4e0, `seal_airesponse.cpp`: GetNumEntries, GetEntry). `CZWeapon::ClearTimer(float *)`:
  a timer is passed by HandleFireWeapon (0x2b7858, `kit + 88`), TickLaserDesignator at five
  sites (0x2b8340, 0x2b8408, 0x2b8448, 0x2b848c, 0x2b84f8), CZKit::Init at 0x2be874 only, and
  CAiSDeploy::OnSignal at two sites (0x265d64, 0x265d94; the state's +88); NULL by CZKit::Init
  at 0x2be81c, OnDeath, ~CZSealBody, InStateProne, InStateCrouch, InStateStand and two new
  seal_body functions (0x285760, 0x285890) (all release). The NULL default compiles them all;
  only the timer sites change behaviour. The new
  `CZSealBody::CanMarkNode` (0x2a97a0 (release), the user's name, row 157): AddNewMark then calls
  it instead of its inline body. Done with zSeal (2026-12-10): seal_kit.cpp (Recoil, WillFireWeapon, ClearTimer sites); seal_ai.cpp (grenade callbacks, CAiSDeploy::OnSignal); seal_env.cpp (ammo pickups, CanMarkNode); seal_airesponse.cpp:find_closest_ammo.
- **gamez/zAnim**: zAnimFireWeaponTick calls SetAnimFired(true) in a network game (0x1b8f08
  (release)); the new zAnimRemoveSatchelsTick (0x1b8b50) calls CZWeapon::RemoveSatchels. Done (zAnim part B,
  2026-12-04).
- **gamez/zFTS**: CMission::Close calls CZProjectileList::Dump; _OnMissionComplete calls
  FreezeAll; ftsFixupAiMap builds the ammo record with the constructor and AddEntry; a new
  function 0x1fbff0 (release, `fts_mission.cpp`) calls ClearTimer(NULL).
- **Apps/FTS/hud**: BitmapReticule::HudTick calls ClearTimer(NULL) (0x3ef80c (release)). Done (Apps/FTS/hud part B, 2026-12-04).
- **gamez/zNetwork**: CZWeapon::PreTick reads CZNetGame::m_game_type at +0xe9 (was +0xd9).
- zWeapon does not call the new CNodeEx slot +0x10 (`IsAlive`): its virtual calls on a node
  extension are all OnWeaponHit (+8).

## Behaviour risks for stage 5

- Blasts now reach their proximity hits one per tick (up to 127), each after a line test from
  the blast through the materials (penetration scales the radius^2); a direct-fire DI is held per
  detonating projectile. With the 60 direct DIs taken a blast applies no hits at all.
- A projectile's slot is freed only through the to-be-removed state: HandleTimers never returns 1
  now (the PostTick's result is false while the slot lives).
- AI accuracy is computed from the range (GetAccuracy was 1.0), with new AI range defaults.
- HandleImpact walks a person's node to the top without a NULL test of the first parent, and
  calls IsGrenadeLauncherAmmo on an unchecked dynamic_cast (both as the release).
- `m_nohit_time` has no writer found: if one exists elsewhere, hits are skipped while it runs.
- ClearTimer's callers in zSeal still pass nothing (NULL): they clear any registered timer. Done with zSeal (2026-12-10): seal_kit.cpp / seal_ai.cpp pass &m_lase_timer.
- Tracers: every weapon but pistols, sniper rifles and the two silenced ones may fire them
  (was: every weapon from id 30 on, the sniper rifles included).
- Placed C4 / claymores detonate when the node they were placed on goes inactive; attached
  charges follow their node.

## Corrected on the way, not release changes

- `CZWeapon::AI_PARAMS::SetDefaults`: the source's `else { m_version = (u8)version; }` was in
  neither executable (both branch past it when the versions agree: 0x31ca38, 0x337468
  (release)); removed.
