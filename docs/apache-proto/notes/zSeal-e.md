# zSeal, list e: seal_body, seal_env, seal_cfg, seal_aievent, seal_handsig

Check of list e of `gamez/zSeal` (289 uncertain rows, 15 sampled deviating rows of which 12 are also
uncertain rows, and the 13 exact rows the list does not print) by apache-proto-check-g25, 2026-12-15, at
HEAD b8f7d5c3. Words: "SOCOM 2" is the SOCOM 2 prototype (s2_proto.elf, the tool's "release"); "SOCOM 1"
is the SOCOM 1 release (SCUS_971.34, the tool's "prototype"). Evidence is call places in paired callers
(the pair masked, the callers' call lists aligned), callers that agree through the map, paired calls both
sides share, vtable slots read through the RTTI names, member offsets, constants, static initialiser
registrations and, for small functions, the bodies. The settled blocks of zSeal-a, zSeal-b and zSeal-c
were treated as settled. Ghidra was only read. 305 rows are settled below: 188 pairs (180 of the tool's
pairs confirmed, 8 new pairs), 66 new and 51 removed.

## What changed

- **The damage model was rebuilt around a location parameter.** SOCOM 1 has one function per body part
  and level: six `Set*Damage(int)`, four `Get*Damage(float, float)`, five `Damage*(float, float)`, six
  `Damage*(CZProjectile*)`, plus `DamageRandomLocation`, `FindHighestProximityDamage` and `SetArmor`.
  SOCOM 2 keeps per-location float arrays (+0xff8.., +0x1000..) and three functions that take a
  DAMAGE_LOCATION: 0x2dfc30 (the remote setter; `IncrementalUpdateRemoteSeal` calls it six times, for
  locations 0, 3, 5, 4, 2, 1, at the places of the six setters), 0x2dfcb0 (damage by amount: a switch
  over six locations with `ResolveDamage`) and 0x2dfe40 (damage from a projectile;
  `HandleDamageNonExplosive` calls it six times where SOCOM 1 called the six `Damage*(CZProjectile*)`).
  The hit animation moved out of the damage functions into `UpdateHealth`, which now calls
  `FindRandomDamageAnim`. The tool paired 0x2dfcb0 with `DamageBody(float, float)` and 0x2dfe40 with
  `DamageLLeg(CZProjectile*)`; these are merges of five and six equal functions, so the SOCOM 2 rows are
  new and every SOCOM 1 per-location function is removed. The alternative (keeping one of the five or six
  as the pair) would be arbitrary.
- **FlingBody is split in two.** 0x2bbc30 takes FlingBody's arguments (point, two floats) and stores them
  at +0x12a4..+0x12b4; it stands at FlingBody's call place in `HandleDamageExplosive`. 0x2bb6d0 holds the
  body (the stored values, `Sub`, `Normalize`, `DropBody`, `AbortWeaponChange`, `ClearToBase`,
  `ReleaseLadder`, `PushBlend`, `CQuat::Apply`, `Scale`, the constant 0x42c43334, the same 144-byte frame)
  and runs after the damage in `HandleGrenadeExplosion`, `RemoteWeaponDamageVictim` and `OnWeaponHit`.
  By the house rule the body gets the pair (FlingBody = 0x2bb6d0) and 0x2bbc30 is new.
- **Anim lookups moved into AnimSet.** SOCOM 1's `CZSealBody::BaseAnim(AnimType)` 0x28c490, both
  `BaseAnim_0` (0x28bd70, 0x28c420), `GetAnimByType` 0x28a2f0 and `BaseFirePose` 0x28c500 are gone; their
  callers use the AnimSet lookups 0x318db0 / 0x318c30 and `FirePosAnim`. The base-anim comparisons that
  SOCOM 1 inlines (current anim id against `AnimSet::BaseAnim(type)`) go through the new 0x2b4ea0
  (`IsBaseAnim`), and SOCOM 1's inline test at the start of `PushBlend` became the bool function 0x2c6560,
  which the tool paired with `BaseAnim(AnimType)`. `RefPoint` and `RefPointY` now read the ref point from
  the anim record (+0x4c..+0x54, flag bit at +0x4a) instead of the body's list at +0xe94/+0xe98, which hid
  them from the tool (0x2c8bf0, 0x2c8bb0). `RePose` 0x2ba5b0 swaps each blend-stack anim for the item's
  pose instead of popping and pushing.
- **IsJumping and IsLanding are shifted by one.** SOCOM 2 0x2c4cb0 tests base anims 8 and 9 and 0x2c4c70
  tests 10 and 11, exactly as SOCOM 1's `IsJumping` and `IsLanding`, and every shared caller
  (`CanDoAction`, `CanFire`, `CanUsePickup`, `SampleActionAvailable`) calls them in that order. The tool
  paired 0x2c4cb0 with `IsLanding`, 0x2c4de0 (a new test over 17, 19 and 25) with `IsJumping`, and left
  0x2c4c70 unpaired. `IsLandingFromFall` and `IsFalling` are right (their AnimType globals keep the order).
- **Jump moved.** SOCOM 1's `Jump` 0x27f480 is SOCOM 2 0x2bb150 (the same opening with moved fields:
  bit 5 of +0xf86 to +0x105a, +0x1000 to +0x12ec, +0xfec to +0x12d8; the only caller of `OKToJump` on both
  sides); its call moved from `CheckDIFwd1` into `CZSealBody::Tick`. The tool's pair 0x2bb0d0 is a new
  128-byte jump test called by `PostCheckDIDown`.
- **Ladders.** `ClimbLadderDown` and `ClimbLadder` keep their call place and branch in `ImpactFront`
  (the 15.0 height test, the down flag) and their state-5 early outs, but became readiness tests; the
  anim pushes moved into 0x2bc510 and 0x2bc700, called by the new ladder attach 0x2eaa70 (list d). They push
  45/46 and 45/44 where SOCOM 1 pushed 47/48 and 47/46, which fits a shift of two in the AnimType values
  there (guess, not used for any pair).
- **Network anim replay.** The new 0x2c4e40 (2448 bytes, called by `PushBlendAnimPacketHandler`) replays
  pushed blends by kind; around it SOCOM 2 split many anim steps into small functions that each call
  `NetSendPushBlend` (0x2bb4d0, 0x2bd3f0, 0x2bd5e0, 0x2dc6d0, 0x2dc770, 0x2c57d0 and others).
- **AnimSetup** is SOCOM 2 0x2c8f10 (called by the `CZSealBody` constructor between `WepWaitOn` and
  `AddDIPolys`; `BodyAddAnim`, the anim-set name loop, `BindAnimSet`, then `Top`, `Begin`, `Snap`). The
  AnimSet* vector it walks (0x5c17d0) is accessed through eight new iterator helpers 0x2b59f0..0x2b5ab0,
  which stand at SOCOM 1's `vector_pod` `data()` places. `ReadMotionRdr` and `InitMotionRdrFile` are gone
  (the motion tags are read in zBone 0x2044a0).
- **CZSealBody vtable** (SOCOM 1 0x4899f0, 21 slots; SOCOM 2 0x5541c0, 25 slots): +0xc is new (0x212530)
  and `PostPreTick` (SOCOM 1 +0x18) is gone, so the slots from +0x1c on keep their offsets; +0x5c
  (0x219440), +0x60 (0x219450) and +0x68 (0x219470) are new. The body-part pointers moved by +0xac (head
  +0x28c to +0x338, neck +0x290 to +0x33c, target +0x294 to +0x340), which is how `GetNeckPosW`,
  `GetHeadPosW` and `GetTargetPosW` (+0x30, +0x34, +0x38) were confirmed.
- **Smaller changes.** `InAirControl` is inlined into `SealAnim`. `RaiseBinoculars` and `LowerBinoculars`
  are gone with their caller `CZKit::SetCurItemState`. `HandleStunFromHit` became two 72-byte
  `HandleStunDamage` wrappers (0x2db470, 0x2db4c0). The per-entry readers of the three
  `Read*Animations` functions were split out (0x2de200, 0x2de360, 0x2de4c0). `ChangeWeapon` lost two anim
  parts to 0x2e0e50 and 0x2e0fe0. 0x2c8db0 wraps `BindAnimSet(AnimSet*)` with default arguments and took 9
  of its 13 SOCOM 1 call places. The CHandSignal array of `__sinit_seal_handsig.cpp` shrank from 12
  elements of 8 bytes to 6 of 6. `SetBodyDamage`'s place in `IncrementalUpdateRemoteSeal` is gone; the
  tool's partner 0x2896c0 sets a new state byte (+0xf7e) from a new message field (+0x88).

## The 0.70 line

Committed pairs of this list, by the tool's similarity (sampled rows that are also uncertain rows counted
once):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 56 | 51 | 5 |
| 0.30 to 0.50 | 74 | 72 | 2 |
| 0.50 to 0.70 | 40 | 39 | 1 |
| 0.70 and above, sampled | 3 | 3 | 0 |
| 0.70 and above, other list rows (13 exact not listed, 1 exact, 1 unsure) | 15 | 15 | 0 |
| all committed pairs in the list's ranges (cross-check, without c_str) | 213 | 205 | 8 |

Below the line 162 of 170 pairs are right (95.3%). The wrong ones: below 0.30 0x2896c0 (SetBodyDamage),
0x2c4cb0 (IsLanding), 0x2c4de0 (IsJumping), 0x2c6560 (BaseAnim), 0x2dfcb0 (DamageBody(float, float));
0.30 to 0.50 0x2bb0d0 (Jump), 0x2c8ee0 (GetAnimByType); 0.50 to 0.70 0x2dfe40 (DamageLLeg(CZProjectile*)).
The cross-check adds the 20 unsampled deviating rows at 0.70 and above (all confirmed by call place or
callers, not settled here: they are not list rows), the five CharacterDynamics rows already settled
(they agree); `basic_string::c_str` 0x2b5a50, the 214th committed pair in the ranges, is in list a.

## How the tool did

- deviating: 152 rows, 151 right; the wrong one is the IsLanding one-off shift.
- weak (slot-only): 10 rows, all right; every one has its SOCOM 2 call place.
- unsure: 12 rows, 5 right (`PostFall`, `GetTerrainMotionFactor`, `ApplyFall`, `ChangeWeapon`,
  `__sinit_seal_aievent.cpp`), 7 wrong.
- exact: 14 rows, all right; 0x2dec00 (`__vector_deleter<AnimType>` constructor, 20 identical bytes) has
  a different caller (`__sinit_anim.cpp` instead of `AnimSet::Load`) but keeps its place next to
  `~vector<AnimType>`.
- new: 66 rows, 59 really new, 7 missed pairs (0x2bb150 Jump, 0x2bb6d0 FlingBody, 0x2c8f10 AnimSetup,
  0x2ba5b0 RePose, 0x2c8bf0 RefPoint, 0x2c8bb0 RefPointY, 0x2c4c70 IsLanding).
- removed: 51 rows, 46 really removed, 5 missed pairs (the same functions from the SOCOM 1 side).
- Low similarity in this list mostly means rewritten bodies that kept their place: the stance family
  (`Hang_0` to `SetStance`, 0.17 to 0.62), `PushBlend` (0.22), `ClearStack` (0.40), `CheckAnim` (0.19)
  and the ladder functions (0.25 to 0.29) are all right by call place or internal calls.

## Conflicts

None. No address of this block is settled differently in settled-pairs.tsv or in the settled blocks of
zSeal-a, zSeal-b and zSeal-c.

## Open questions

- **Placement of the unowned new rows.** The file-name strings in this area are `seal.cpp` (0x51e968),
  `seal_anim.cpp` (0x51f628), `seal_create.cpp` (0x520cb0), `seal_env.cpp` (0x521710, used by 0x2de040,
  0x2de090, 0x2def50, 0x2df1f0, 0x2e9af0, 0x2eec80) and `seal_tasks.cpp` (0x521e78); there is no
  `seal_body.cpp`, `seal_cfg.cpp`, `seal_aievent.cpp` or `seal_handsig.cpp` string. The eight iterator
  helpers 0x2b59f0..0x2b5ab0 lie between `RestrainBuddy` and `AlignToRestrainBuddy`, inside seal_body.cpp's
  range: template instances emitted with their first user there (seal_body.cpp). 0x2d62f0 (caller
  `Tick_0`) lies between `ApplyFall` and `CharacterDynamics::Load`, inside seal_env.cpp's range; by
  address seal_env.cpp (guess).
- **Merged damage functions.** 0x2dfc30, 0x2dfcb0 and 0x2dfe40 are settled as new and their SOCOM 1
  per-location sources as removed. If the merge should keep one pair each, `SetBodyDamage`,
  `DamageBody(float, float)` and `DamageBody(CZProjectile*)` are the obvious choices.
- **Ladder pushes.** 0x2bc510 and 0x2bc700 hold the PushBlend part of `ClimbLadderDown` and
  `ClimbLadder` only if the AnimType values near 45 shifted by two; the AnimType table (zAnim) can settle
  it.
- **0x32e5c0** has the role of SOCOM 1's `CanHearAttenuatedExplosionEvent` (hearing attenuation, now
  between map locations, with `CanSeeLine`, without `rand`); settled as new because the body and the
  arguments are different.
- **0x2896c0** sets a byte at +0xf7e from message field +0x88 and +0xfd3 on a change from 3 to 1; what
  the state is (guess: a stance or posture for remote seals) needs the message layout.

## Hints for other checkers

- **List a.** `basic_string::c_str` 0x2b5a50 (paired with SOCOM 1 0x3a40a0) sits among the anim-set
  iterator helpers and is called by `AnimSetup` 0x2c8f10. `NEW_2fc3f0` calls `RePose` 0x2ba5b0,
  `ChangeToRifleMode` and `ChangeToPistolMode`.
- **List b.** 0x2a0bf0 calls 0x2c8ee0, which stores an anim variant (+0x12c6) and rebinds the blend stack
  (0x2ba6e0).
- **List c.** 0x32ccf0 is split out of `CSealCtrlAi::HandleEvent`: it holds SOCOM 1's explosion-hearing
  block (`IsTargetValid` twice, `GetTimeAcquired`, the hearing test 0x32e5c0, `rand`, `AcquireAiAware`,
  `CanSeeLine`).
- **List d.** 0x2eaa70 is the ladder attach: `GetLadderByIndex`, `RefPoint` 0x2c8bf0 and the ladder anim
  pushes 0x2bc510 and 0x2bc700; callers 0x2c4e40 and 0x2ea4c0.
- **List f.** 0x28a5b0 is not `SetMPStats` although it stands at its place in
  `IncrementalUpdateRemoteSeal`: it counts team members and calls `CValve::MakeCallbacks` twice (callers
  `CSealStats::Rescue`, `Bomb`, `Kill`, `DeductKill`, `UpdateMvpScore`, `CMPExitState::Tick`). 0x2894e0
  calls `AbortWeaponChange` and the death anim pick 0x2db260; 0x28b6a0 and 0x28bb10 call the anim starts
  0x2e1150 and 0x2e1250 and `IsFalling`; 0x2925e0 calls the collision push 0x2bc430; 0x296690 calls
  `CanProneAimNow` and the test 0x2c4de0.
- **zAnim-b.** 0x318db0 (`j 0x318c30` with a2 = 0) replaced `CZSealBody::GetAnimByType` at its places in
  `Tick`, `BlendedClimb`, `AddBlendOverlay` and `CheckDILadder`; 0x318c30 takes (set, type, variant).
- **zEntity-a.** 0x286d50 (reached from `CPickup::Create`) calls `FillNetworkAmmoPickupValues`,
  `SendAmmoPUMessage` and `SendWeaponPUMessage`; 0x2870d0 stands at `RemotePickupItem`'s place in
  `PickupItem`.
- **Apps-FTS-state-a.** 0x3e6710 calls 0x2df8c0 (raises a per-index float at +0xfdc), the fling recorder
  0x2bbc30, `IsFalling`, `IsLandingFromFall` and `UpdateHealth`.
- **zNode.** Of the `vector_pod` copies used by `~CObjAnims`, the swap is 0x2c7630 (exchanges three words);
  0x2c7670 only clears the word at +4 and 0x2c7680 is the constructor.

## Settled pairs

```
release	prototype	basis	checker	date
0x20c720	0x288cf0	~CActiveAnimList: registered as a destructor by __sinit_seal_body.cpp on both sides; SOCOM 2 also calls it from ~RTArray<CZBodyAnimBlend>; 1 of 2 paired calls common	apache-proto-check-g25	2026-12-15
removed	0x2798d0	FindValidReticleGotoLoc: its callers OrdersMenu::SetupTuples and RefreshContext are gone; nothing with its calls at its places in OnCommand and IssueCommand	apache-proto-check-g25	2026-12-15
removed	0x27aad0	RestoreCameraPosition: 8-byte callback; no reference in SOCOM 2	apache-proto-check-g25	2026-12-15
removed	0x27f280	LowerBinoculars: gone with its caller CZKit::SetCurItemState; no CSequence::Clear caller of this shape in SOCOM 2	apache-proto-check-g25	2026-12-15
removed	0x27f310	RaiseBinoculars: gone with its caller CZKit::SetCurItemState; no CSequence::Start caller in the candidates (0x2e0e50, 0x2e1150, 0x2e1250 are weapon and anim code)	apache-proto-check-g25	2026-12-15
removed	0x283450	InAirControl: inlined into SealAnim; its call sequence (Top, fabsf twice, Representative, SetRepresentativeWt) stands at its place	apache-proto-check-g25	2026-12-15
removed	0x285760	CheckRestoreAnimSet: its place in SealAnim holds only fabsf; no function with its calls	apache-proto-check-g25	2026-12-15
0x287110	0x299250	FillNetworkAmmoPickupValues: the same three calls in the same order; its call moved from DropAmmo into the new 0x286d50 (reached from CPickup::Create, which also sends the ammo and weapon pickup messages)	apache-proto-check-g25	2026-12-15
removed	0x287500	DMENetInit: 8-byte stub; its caller DMENetInitPacketHandler is gone	apache-proto-check-g25	2026-12-15
0x2896c0	new	setter for a new remote-state byte (+0xf7e, message field +0x88), called by IncrementalUpdateRemoteSeal after the six location-damage calls; sets +0xfd3 on a change from 3 to 1; the tool's pair with SetBodyDamage is wrong	apache-proto-check-g25	2026-12-15
removed	0x28a2f0	GetAnimByType: its callers (Tick, BlendedClimb, AddBlendOverlay, CheckDILadder) call the AnimSet lookup 0x318db0 directly	apache-proto-check-g25	2026-12-15
removed	0x28a610	ReadMotionRdr: gone; its reading work went to zBone (0x2044a0)	apache-proto-check-g25	2026-12-15
removed	0x28bd70	BaseAnim_0(CZBodyAnim*, SEAL_ITEM): the item pose table moved into FirePosAnim and the AnimSet lookups (RePose 0x2ba5b0 calls those)	apache-proto-check-g25	2026-12-15
removed	0x28c420	BaseAnim_0(AnimType, SEAL_ITEM): see BaseAnim_0(CZBodyAnim*, SEAL_ITEM)	apache-proto-check-g25	2026-12-15
removed	0x28c490	BaseAnim(AnimType): returned a CZBodyAnim* through AnimId, GetAnimById and BaseAnim_0; the work went to FirePosAnim and the AnimSet lookup 0x318db0	apache-proto-check-g25	2026-12-15
removed	0x28c500	BaseFirePose: its only caller RePose (SOCOM 2 0x2ba5b0) tests IsBaseAnim instead	apache-proto-check-g25	2026-12-15
removed	0x28c6a0	BodyWepPart: inlined; its places in GetNodePos, GetFirepointNode and GetFirepointPos hold CZKit::GetCurItemType (0x2f0eb0)	apache-proto-check-g25	2026-12-15
removed	0x28c6f0	ClearBodyPartNames_Map: its place in CMission::Close is empty	apache-proto-check-g25	2026-12-15
removed	0x28c8a0	InitMotionRdrFile: its place in CMission::Init is empty	apache-proto-check-g25	2026-12-15
removed	0x2994e0	RemotePickupItem: PickupItem's place holds 0x2870d0, 0x2f0d80 and 0x2f0f70; no function with its calls	apache-proto-check-g25	2026-12-15
removed	0x29ad80	SetArmor: its place in the CZSealBody constructor holds a memcpy (the armour table is copied)	apache-proto-check-g25	2026-12-15
removed	0x29b020	DamageRandomLocation: HandleGrenadeExplosion calls rand and the location damage 0x2dfcb0 at its place	apache-proto-check-g25	2026-12-15
removed	0x29bd60	FindHighestProximityDamage: its place in DamageLLeg(CZProjectile*) is empty in 0x2dfe40	apache-proto-check-g25	2026-12-15
removed	0x29bea0	SetRLegDamage: merged into the location setter 0x2dfc30	apache-proto-check-g25	2026-12-15
removed	0x29c000	SetLLegDamage: merged into the location setter 0x2dfc30	apache-proto-check-g25	2026-12-15
removed	0x29c160	SetRArmDamage: merged into the location setter 0x2dfc30	apache-proto-check-g25	2026-12-15
removed	0x29c2c0	SetLArmDamage: merged into the location setter 0x2dfc30	apache-proto-check-g25	2026-12-15
removed	0x29c420	SetHeadDamage: merged into the location setter 0x2dfc30	apache-proto-check-g25	2026-12-15
removed	0x29c560	SetBodyDamage: the six Set*Damage(int) setters were merged into 0x2dfc30, called six times at their places in IncrementalUpdateRemoteSeal	apache-proto-check-g25	2026-12-15
removed	0x29cb00	SetMPStats: its places in IncrementalUpdateRemoteSeal hold 0x28a5b0, a valve and team counter update with other calls, not this	apache-proto-check-g25	2026-12-15
removed	0x29e720	~vector<CZDecalDef>: no reference in SOCOM 2	apache-proto-check-g25	2026-12-15
removed	0x29ed00	__vector_deleter<AnimType>::data: inlined; its places in the three Read*Animations readers hold the new per-entry readers 0x2de200, 0x2de360, 0x2de4c0	apache-proto-check-g25	2026-12-15
removed	0x2a02a0	HandleStunFromHit: its place in HandleSmokeAndGas holds the two 72-byte HandleStunDamage wrappers 0x2db470 and 0x2db4c0	apache-proto-check-g25	2026-12-15
removed	0x2a0500	HandleStunRecovery: its place in TickStun is empty	apache-proto-check-g25	2026-12-15
removed	0x2a0dc0	GetBodyDamage: the damage levels were replaced by per-location floats (0x2dfc30, 0x2dfcb0)	apache-proto-check-g25	2026-12-15
removed	0x2a0e70	GetArmDamage: see GetBodyDamage	apache-proto-check-g25	2026-12-15
removed	0x2a0ef0	GetLegDamage: see GetBodyDamage	apache-proto-check-g25	2026-12-15
removed	0x2a0f70	GetHeadDamage: see GetBodyDamage	apache-proto-check-g25	2026-12-15
removed	0x2a0fe0	DamageBody(float, float): merged into 0x2dfcb0 with the other per-location (float, float) functions	apache-proto-check-g25	2026-12-15
removed	0x2a1190	DamageBody(CZProjectile*): merged into 0x2dfe40	apache-proto-check-g25	2026-12-15
removed	0x2a1500	DamageRLeg(float, float): merged into 0x2dfcb0	apache-proto-check-g25	2026-12-15
removed	0x2a16b0	DamageRLeg(CZProjectile*): merged into 0x2dfe40	apache-proto-check-g25	2026-12-15
removed	0x2a1a20	DamageLLeg(float, float): merged into 0x2dfcb0	apache-proto-check-g25	2026-12-15
removed	0x2a1bd0	DamageLLeg(CZProjectile*): merged into 0x2dfe40 with the other five Damage*(CZProjectile*)	apache-proto-check-g25	2026-12-15
removed	0x2a1f00	DamageHead(CZProjectile*): merged into 0x2dfe40	apache-proto-check-g25	2026-12-15
removed	0x2a2820	DamageLArm(float, float): merged into 0x2dfcb0	apache-proto-check-g25	2026-12-15
removed	0x2a29f0	DamageLArm(CZProjectile*): merged into 0x2dfe40	apache-proto-check-g25	2026-12-15
removed	0x2a2cf0	DamageRArm(float, float): merged into 0x2dfcb0	apache-proto-check-g25	2026-12-15
removed	0x2a2ec0	DamageRArm(CZProjectile*): merged into 0x2dfe40	apache-proto-check-g25	2026-12-15
removed	0x2a3750	__vector_imp<CZBodyPart*>::operator[]: inlined in ChangeWeapon	apache-proto-check-g25	2026-12-15
removed	0x2a3760	__vector_imp<CZBodyPart*>::size: inlined in ChangeWeapon	apache-proto-check-g25	2026-12-15
0x2b5110	0x279b50	AdrenalineIncr: callers agree (6 of 6); call place agrees in 6 of 9 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2b5170	0x279bb0	Adrenaline: callers agree (2 of 2); call place agrees in 2 of 2 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2b5180	0x279bc0	CZSealBody::ResetGear: callers agree (3 of 3); call place agrees in 3 of 3 SOCOM 1 call places; 10 of 10 paired calls common	apache-proto-check-g25	2026-12-15
0x2b5450	0x279e80	Action: caller agrees; GetAnimationNode, GetObjAnim and PushBlend in the same order (3 of 4 paired calls common)	apache-proto-check-g25	2026-12-15
0x2b55d0	0x279ff0	RestrainBuddy: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 13 of 19 paired calls common	apache-proto-check-g25	2026-12-15
0x2b59f0	new	anim-set vector iterator !=, used with 0x2b5a10..0x2b5ab0 over the AnimSet* vector 0x5c17d0 by RestrainBuddy, BindAnimSet(const char*), 0x2c8f10, 0x318950 and CAiSSurrender::Tick at SOCOM 1's vector_pod data() places	apache-proto-check-g25	2026-12-15
0x2b5a10	new	anim-set vector end (data + 4*size); see 0x2b59f0	apache-proto-check-g25	2026-12-15
0x2b5a30	new	anim-set vector iterator post-increment; see 0x2b59f0	apache-proto-check-g25	2026-12-15
0x2b5a70	new	returns this+56 (the AnimSet name string); see 0x2b59f0	apache-proto-check-g25	2026-12-15
0x2b5a80	new	anim-set vector iterator dereference; see 0x2b59f0	apache-proto-check-g25	2026-12-15
0x2b5a90	new	anim-set vector iterator copy; see 0x2b59f0	apache-proto-check-g25	2026-12-15
0x2b5aa0	new	anim-set vector begin (+8 data); see 0x2b59f0	apache-proto-check-g25	2026-12-15
0x2b5ab0	new	anim-set vector iterator default constructor (returns this); see 0x2b59f0	apache-proto-check-g25	2026-12-15
0x2b5ac0	0x27a420	CZSealBody::AlignToRestrainBuddy: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 3 of 4 paired calls common	apache-proto-check-g25	2026-12-15
0x2b5df0	0x27a650	CZSealBody::RestrainBuddyCallback: callers agree (1 of 1); 1 of 1 paired calls common	apache-proto-check-g25	2026-12-15
0x2b5e00	0x27a660	StabBuddy: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 11 of 12 paired calls common	apache-proto-check-g25	2026-12-15
0x2b6060	0x27a890	CZSealBody::AlignToStabBuddy: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 3 of 4 paired calls common	apache-proto-check-g25	2026-12-15
0x2b62e0	0x27aac0	StabBuddyCallback: callers agree (1 of 1); 1 of 1 paired calls common	apache-proto-check-g25	2026-12-15
0x2b62f0	0x27aae0	DetachBody: callers agree 5 of 6; call place agrees in 9 of 9 SOCOM 1 call places; 10 of 10 paired calls common	apache-proto-check-g25	2026-12-15
0x2b65a0	0x27ad50	PutdownBuddy: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 6 of 8 paired calls common	apache-proto-check-g25	2026-12-15
0x2b67e0	0x27ae90	PickupBuddy: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 10 of 12 paired calls common	apache-proto-check-g25	2026-12-15
0x2b6ae0	0x27b0e0	CrouchToPickupBuddy: callers agree 2 of 2; call place agrees in 1 of 2 SOCOM 1 call places; 9 of 19 paired calls common	apache-proto-check-g25	2026-12-15
0x2b6e50	0x27b5a0	CrouchToPickupBuddyCallback: callers agree (1 of 1); 1 of 2 paired calls common	apache-proto-check-g25	2026-12-15
0x2b6f40	0x27b610	PickupBuddyCallback: callers agree (1 of 1); 1 of 1 paired calls common	apache-proto-check-g25	2026-12-15
0x2b6f50	0x27b620	CZSealBody::FinishWeaponChange: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 4 of 4 paired calls common	apache-proto-check-g25	2026-12-15
0x2b7070	0x27b6e0	BlendOverlayPreTick: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 11 of 11 paired calls common	apache-proto-check-g25	2026-12-15
0x2b7390	0x27b930	Tick_0: callers agree (1 of 1); 62 of 72 paired calls common	apache-proto-check-g25	2026-12-15
0x2b8510	0x27c9e0	UseVelY: callers agree (3 of 3); call place agrees in 2 of 5 SOCOM 1 call places; 2 of 2 paired calls common	apache-proto-check-g25	2026-12-15
0x2b8550	0x27ca30	Recoil: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 160 of 170 paired calls common	apache-proto-check-g25	2026-12-15
0x2ba510	new	recoil accumulator: adds the argument to the float at +0x3a8, capped at 10.0; caller CZKit::Recoil	apache-proto-check-g25	2026-12-15
0x2ba540	0x27eae0	PerformAction: callers agree (2 of 2); call place agrees in 5 of 5 SOCOM 1 call places; 2 of 3 paired calls common	apache-proto-check-g25	2026-12-15
0x2ba5b0	0x27eb60	RePose: missed pair; at RePose's call places in BlendOverlayPreTick, PostChangeWeapon and ChangeWeapon (3 of 4 SOCOM 1 callers); the same SEAL_ITEM argument, the same early out on one base anim, then a pass over the blend stack swapping each anim for the item's pose (FirePosAnim and AnimSet lookups replace BaseFirePose/BaseAnim_0 and the pop/push)	apache-proto-check-g25	2026-12-15
0x2ba6e0	new	rebinds every blend-stack anim to the variant at +0x12c6 (two 0x318c30 lookups each), Snap, then copies the top anim's time; caller 0x2c8ee0	apache-proto-check-g25	2026-12-15
0x2ba7e0	0x27edb0	UpdatePeek: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 15 of 19 paired calls common	apache-proto-check-g25	2026-12-15
0x2bab70	0x27f170	BaseState: callers agree (3 of 3); call place agrees in 4 of 6 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2babe0	0x27f1e0	PeekBaseState: callers agree (3 of 3); call place agrees in 3 of 3 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2bac80	new	action anim start (ClearToBase, PushBlend, AnimSet lookups 0x318dc0/0x318b30, NetSendPushBlend); caller CSealCtrl::OnActionButton	apache-proto-check-g25	2026-12-15
0x2bada0	new	action availability test (GetNode twice, the 0x2c6560 test); callers OnActionButton and PerformProximityActions	apache-proto-check-g25	2026-12-15
0x2baec0	new	landing anim step (Top, NetSendPushBlend); caller PostCheckDIDown	apache-proto-check-g25	2026-12-15
0x2baf80	new	flag test (virtual +0x34, bit 1 of +0x105d); caller PostCheckDIDown	apache-proto-check-g25	2026-12-15
0x2baff0	new	landing anim push (PushBlend, NetSendPushBlend); caller PostCheckDIDown	apache-proto-check-g25	2026-12-15
0x2bb0d0	new	jump test (virtual +0x34, IsBaseAnim(9), the 0x2c6560 test), called by PostCheckDIDown; the tool's pair with Jump is wrong (Jump is 0x2bb150)	apache-proto-check-g25	2026-12-15
0x2bb150	0x27f480	Jump: missed pair; the same opening with moved fields (virtual +0x34, bit 5 of +0xf86 -> +0x105a, the float +0x1000 -> +0x12ec, +0xfec against a constant -> +0x12d8); the only caller of OKToJump on both sides; its call moved from CheckDIFwd1 into CZSealBody::Tick	apache-proto-check-g25	2026-12-15
0x2bb4d0	new	stance anim change (IsBaseAnim, PopBlend, two PushBlend, NetSendPushBlend); callers UpdateStance and the network handler 0x2c4e40	apache-proto-check-g25	2026-12-15
0x2bb6d0	0x27f650	FlingBody: missed pair, split in two; this is the body: reads the arguments stored by 0x2bbc30, then Sub, Normalize, DropBody, AbortWeaponChange, ClearToBase, ReleaseLadder, PushBlend, CQuat::Apply and Scale, the constant 0x42c43334 and the same 144-byte frame; called after the damage by HandleGrenadeExplosion, RemoteWeaponDamageVictim and OnWeaponHit	apache-proto-check-g25	2026-12-15
0x2bbc30	new	records a pending fling: takes FlingBody's arguments (point, two floats) and stores them at +0x12a4..+0x12b4; stands at FlingBody's call place in HandleDamageExplosive (also called by HandleGrenadeExplosion, RemoteWeaponDamageVictim, HandleDamageNonExplosive, 0x3e6710); the front half of the split FlingBody	apache-proto-check-g25	2026-12-15
0x2bbd20	0x27fa60	DropBody: callers agree 2 of 2; call place agrees in 4 of 4 SOCOM 1 call places; 2 of 6 paired calls common	apache-proto-check-g25	2026-12-15
0x2bbe70	0x27fb70	OKToStand: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 8 of 8 paired calls common	apache-proto-check-g25	2026-12-15
0x2bbfe0	0x27fcc0	OKToJump: Jump (SOCOM 2 0x2bb150) is its only caller on both sides; the same calls in order (PartInSpace, GetNode, SetCameraCollideFlagRequired, the intersect calls) and the constant 0x41a00060	apache-proto-check-g25	2026-12-15
0x2bc130	0x27fe60	DoWallStop: called by CZSealBody::Tick on both sides, in the block that also holds Jump (0x2bb150), whose call moved into Tick	apache-proto-check-g25	2026-12-15
0x2bc1a0	new	fall anim step (Top, PopBlend, PushBlend); caller PostCheckDIDown	apache-proto-check-g25	2026-12-15
0x2bc260	0x27fef0	SlideLadderDown: called from OnActionButton on both sides; pushes the same two adjacent AnimType globals (8 bytes apart, same order, stance 5); the ClearToBase became a PopBlend loop and a NetSendPushBlend was added (also called by LadderClimbTick)	apache-proto-check-g25	2026-12-15
0x2bc3b0	new	ladder slide test (IsBaseAnim, the 0x2c6560 test); callers LadderClimbTick and OnActionButton	apache-proto-check-g25	2026-12-15
0x2bc430	new	collision push anim (IsBaseAnim, 0x20bca0, Representative, NetSendPushBlend); callers CollidePlayers and 0x2925e0	apache-proto-check-g25	2026-12-15
0x2bc510	new	ladder anim push (PopBlend loop, PushBlend 45 and 46, NetSendPushBlend); caller the new ladder attach 0x2eaa70; holds the push part of SOCOM 1's ClimbLadderDown (guess: AnimType values shifted by 2)	apache-proto-check-g25	2026-12-15
0x2bc650	0x27ffc0	ClimbLadderDown: the same call place and branch in ImpactFront (the 15.0 height test, the down flag set after it, before ClimbLadder); the same state-5 early outs; the ClearStack/PushBlend part moved out (see 0x2bc510), so the SOCOM 2 function is now a readiness test (IsBaseAnim, the 0x2c6560 test)	apache-proto-check-g25	2026-12-15
0x2bc700	new	ladder anim push (PopBlend loop, PushBlend 45 and 44, NetSendPushBlend); caller 0x2eaa70; holds the push part of SOCOM 1's ClimbLadder (guess, as 0x2bc510)	apache-proto-check-g25	2026-12-15
0x2bc840	0x280060	ClimbLadder: the same call place in ImpactFront (the else branch of the 15.0 height test, after ClimbLadderDown); the same state-5 early outs; the PushBlend part moved out (see 0x2bc700), the SOCOM 2 function is now a readiness test	apache-proto-check-g25	2026-12-15
0x2bc8f0	0x280100	GetPutativeFirePointW: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 2 of 2 paired calls common	apache-proto-check-g25	2026-12-15
0x2bcb60	0x2803d0	GetThrowAnim: callers agree 2 of 2; call place agrees in 2 of 2 SOCOM 1 call places; 1 of 5 paired calls common	apache-proto-check-g25	2026-12-15
0x2bd0f0	0x280960	BeginThrowItem: callers agree (1 of 1); 4 of 4 paired calls common	apache-proto-check-g25	2026-12-15
0x2bd1a0	new	landing with falling damage (HandleFallingDamage, PopBlend, PushBlend, the death anim pick 0x2db260); callers Tick and PostCheckDIDown	apache-proto-check-g25	2026-12-15
0x2bd320	0x280a00	PostFall: at both of SOCOM 1's places in PostCheckDIDown (after HandleLanding, before ClearStack); its ClearToBase/PushBlend part moved into the new 0x2bd3f0	apache-proto-check-g25	2026-12-15
0x2bd3f0	new	PostFall's anim part split out (ClearToBase, two PushBlend with NetSendPushBlend); callers PostFall and 0x2c4e40	apache-proto-check-g25	2026-12-15
0x2bd5e0	new	knock-down anim start (DropBody, ResetGear, AbortWeaponChange, ReleaseLadder, ClearToBase, PushBlend, NetSendPushBlend); callers FlingBody (0x2bb6d0) and 0x2c4e40	apache-proto-check-g25	2026-12-15
0x2bd860	0x280c50	ClimbOver: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 2 of 4 paired calls common	apache-proto-check-g25	2026-12-15
0x2bd940	0x280cd0	Climb: callers agree (1 of 1); call place agrees in 3 of 3 SOCOM 1 call places; 22 of 24 paired calls common	apache-proto-check-g25	2026-12-15
0x2bdec0	0x2810e0	BlendedClimb: callers agree (1 of 1); call place agrees in 3 of 3 SOCOM 1 call places; 7 of 9 paired calls common	apache-proto-check-g25	2026-12-15
0x2be060	0x281270	Hang_0: stance family in the same order (Hang_0, SetStanceIdle, Prone_0, Prone, Crouch_0, Crouch, Stand_0, Stand, SetStance) with the same internal calls (the *_0 functions call Stand_0); 7 of 8 paired calls common	apache-proto-check-g25	2026-12-15
0x2be1d0	0x2813d0	SetStanceIdle: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 2 of 4 paired calls common	apache-proto-check-g25	2026-12-15
0x2be2e0	0x281470	Prone_0: stance family (same order; Prone calls Prone_0 on both sides, Prone_0 calls Stand_0); 7 of 9 paired calls common	apache-proto-check-g25	2026-12-15
0x2be400	0x281590	Prone: callers agree 1 of 1; call place agrees in 1 of 2 SOCOM 1 call places; 4 of 16 paired calls common	apache-proto-check-g25	2026-12-15
0x2be5e0	0x281890	Crouch_0: stance family (same order; Crouch calls Crouch_0 on both sides, Crouch_0 calls Stand_0); 7 of 9 paired calls common; several SOCOM 1 callers of Crouch_0 call Crouch in SOCOM 2	apache-proto-check-g25	2026-12-15
0x2be7c0	0x281a90	Crouch: stance family (same order; calls Crouch_0 on both sides); 6 of 8 paired calls common	apache-proto-check-g25	2026-12-15
0x2bea40	0x281c10	Stand_0: callers agree 8 of 12; call place agrees in 4 of 20 SOCOM 1 call places; 7 of 8 paired calls common	apache-proto-check-g25	2026-12-15
0x2bebf0	0x281db0	Stand: callers agree 2 of 3; call place agrees in 1 of 5 SOCOM 1 call places; 2 of 3 paired calls common	apache-proto-check-g25	2026-12-15
0x2bed00	0x281e30	SetStance: callers agree 2 of 2; call place agrees in 6 of 8 SOCOM 1 call places; 24 of 51 paired calls common	apache-proto-check-g25	2026-12-15
0x2bf330	0x282790	StanceChanged: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2bf370	0x2827c0	CheckAnim: at its call place in CZSealBody::Tick (between fabsf and SealAnim) on both sides; 11 of 24 paired calls common (PostChangeWeapon, ResetGear, PostFall, PopBlend, DetachBody)	apache-proto-check-g25	2026-12-15
0x2bfb10	0x282c60	CrouchMoveControl: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 17 of 22 paired calls common	apache-proto-check-g25	2026-12-15
0x2bfe30	0x283030	MoveControl: callers agree (2 of 2); call place agrees in 4 of 4 SOCOM 1 call places; 17 of 22 paired calls common	apache-proto-check-g25	2026-12-15
0x2c0150	0x2b1120	GetTerrainMotionFactor: at its call place in CrouchMoveControl and MoveControl (call 6 of 22, between Clear and MixAnims/fabsf) on both sides; returns the motion factor; the body was rewritten (asinf of the slope instead of the anim lookup); SOCOM 1's third caller CSealCtrlAi::PostTick no longer calls it	apache-proto-check-g25	2026-12-15
0x2c02f0	0x283530	ProneControl: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 12 of 23 paired calls common	apache-proto-check-g25	2026-12-15
0x2c0740	0x283920	TurnControl: callers agree (5 of 5); call place agrees in 4 of 5 SOCOM 1 call places; 4 of 4 paired calls common	apache-proto-check-g25	2026-12-15
0x2c08d0	0x283ad0	InStateCarried: callers agree (1 of 1); 11 of 16 paired calls common	apache-proto-check-g25	2026-12-15
0x2c0c40	0x283d10	InStateCarrying: at its call place in SealAnim (after InStateCarried) on both sides	apache-proto-check-g25	2026-12-15
0x2c1000	0x283f90	InStateClimbLadder: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 7 of 10 paired calls common	apache-proto-check-g25	2026-12-15
0x2c1150	0x284110	InStateHang: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 8 of 11 paired calls common	apache-proto-check-g25	2026-12-15
0x2c1380	0x2842e0	InStateProne: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 20 of 33 paired calls common	apache-proto-check-g25	2026-12-15
0x2c18b0	new	stance change test (IsBaseAnim, IsChangingWeapons, the 0x2c6560 test); callers UpdateStance and CSealCtrl::PreTick	apache-proto-check-g25	2026-12-15
0x2c19b0	0x284800	CanProneAimNow: at its first call place in CSealCtrl::PreTick (between the CanCrouch calls); CanProneAim is inlined into it in SOCOM 2	apache-proto-check-g25	2026-12-15
0x2c1a00	0x284870	InStateCrouch: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 40 of 61 paired calls common	apache-proto-check-g25	2026-12-15
0x2c2570	0x285250	CanCrouch: callers agree 1 of 6; call place agrees in 2 of 9 SOCOM 1 call places; 2 of 2 paired calls common	apache-proto-check-g25	2026-12-15
0x2c2630	0x2852f0	UpdateQuadrant: callers agree (4 of 4); call place agrees in 4 of 4 SOCOM 1 call places; 2 of 2 paired calls common	apache-proto-check-g25	2026-12-15
0x2c2a60	new	ground alignment of the body (acosf, Normalize, CQuat::Align, Apply, Add; guess); caller Tick_0	apache-proto-check-g25	2026-12-15
0x2c2d90	0x285890	CZSealBody::RestoreAnimSet: callers agree (1 of 1); 2 of 3 paired calls common	apache-proto-check-g25	2026-12-15
0x2c2df0	0x2858f0	StandTurning: callers agree (1 of 1); call place agrees in 3 of 3 SOCOM 1 call places; 5 of 8 paired calls common	apache-proto-check-g25	2026-12-15
0x2c2fe0	0x285a70	StandStill: callers agree (1 of 1); call place agrees in 3 of 3 SOCOM 1 call places; 14 of 19 paired calls common	apache-proto-check-g25	2026-12-15
0x2c3310	0x285de0	InStateStand: callers agree (1 of 1); 36 of 49 paired calls common	apache-proto-check-g25	2026-12-15
0x2c39a0	0x286430	SmoothXZThrottles: callers agree (2 of 2); 4 of 4 paired calls common	apache-proto-check-g25	2026-12-15
0x2c3c90	0x286630	IsStopped: callers agree (4 of 4); call place agrees in 4 of 4 SOCOM 1 call places; 3 of 3 paired calls common	apache-proto-check-g25	2026-12-15
0x2c3e60	0x286810	SealAnim: callers agree (1 of 1); call place agrees in 2 of 3 SOCOM 1 call places; 14 of 15 paired calls common	apache-proto-check-g25	2026-12-15
0x2c43d0	0x286bd0	SetMovingChangeToPistol: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2c4410	0x286c20	SetMovingChangeToRifle: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 1 of 1 paired calls common	apache-proto-check-g25	2026-12-15
0x2c44a0	0x286cc0	SetMovingPistolReload: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2c44c0	0x286cf0	SetMovingRifleReload: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2c44e0	0x286d20	AddBlendOverlay: at its call place in PushBlend (call 10 of 51, after ClearBlendOverlay); GetAnimByType is replaced by the AnimSet lookup 0x318db0; 3 of 4 paired calls common	apache-proto-check-g25	2026-12-15
0x2c4790	0x286ee0	CanPitch: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 2 of 2 paired calls common	apache-proto-check-g25	2026-12-15
0x2c48a0	0x286fe0	CanHeadLook: callers agree (2 of 2); call place agrees in 2 of 2 SOCOM 1 call places; 2 of 2 paired calls common	apache-proto-check-g25	2026-12-15
0x2c4980	0x2870b0	CanInterrupt: callers agree (2 of 2); 4 of 4 paired calls common	apache-proto-check-g25	2026-12-15
0x2c4b60	0x287240	CanTurn: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 2 of 2 paired calls common	apache-proto-check-g25	2026-12-15
0x2c4be0	new	test over five base anims (AnimType globals) through IsBaseAnim; caller Animate	apache-proto-check-g25	2026-12-15
0x2c4c70	0x2872c0	IsLanding: one-off shift; tests base anims 10 and 11 as SOCOM 1's IsLanding and comes second of the pair in the same four callers; the tool left it unpaired	apache-proto-check-g25	2026-12-15
0x2c4cb0	0x287350	IsJumping: one-off shift; tests base anims 8 and 9 as SOCOM 1's IsJumping, and comes first of the pair in CanDoAction, CanFire, CanUsePickup and SampleActionAvailable as IsJumping does; the tool paired it with IsLanding	apache-proto-check-g25	2026-12-15
0x2c4cf0	new	test over two base anims (the globals after IsLandingFromFall's); callers CanFire and CanDoAction	apache-proto-check-g25	2026-12-15
0x2c4d40	0x2873e0	CZSealBody::IsLandingFromFall: callers agree 3 of 3; call place agrees in 2 of 3 SOCOM 1 call places; 0 of 2 paired calls common	apache-proto-check-g25	2026-12-15
0x2c4d90	0x287470	CZSealBody::IsFalling: callers agree 4 of 4; call place agrees in 4 of 4 SOCOM 1 call places; 0 of 2 paired calls common	apache-proto-check-g25	2026-12-15
0x2c4de0	new	anim test over base anims 17, 19 and 25; callers PrePostTick, 0x296690, SampleActionAvailable, CanFire; the tool's pair with IsJumping is wrong (IsJumping is 0x2c4cb0)	apache-proto-check-g25	2026-12-15
0x2c4e40	new	network push-blend replay: a switch over anim kinds calling PushBlend, ClearToBase, 0x2bb4d0, 0x2eaa70, 0x2bd3f0, 0x2bd5e0, 0x2dc6d0, 0x2dc770; caller PushBlendAnimPacketHandler	apache-proto-check-g25	2026-12-15
0x2c57d0	new	NetSendPushBlend wrapper; callers WeaponHitAnim, 0x2dc6d0, 0x2dc770	apache-proto-check-g25	2026-12-15
0x2c5860	0x287510	PushBlend: callers agree 43 of 53; call place agrees in 73 of 146 SOCOM 1 call places; 10 of 50 paired calls common	apache-proto-check-g25	2026-12-15
0x2c6560	new	base-anim test (bool): blend stack top, type not 10, top+0x2b == 8, then IsBaseAnim over several AnimType globals; SOCOM 1 inlines this test at the start of PushBlend; callers PushBlend, Action, CheckAnim, ClimbLadderDown, ClimbLadder, 0x2bb0d0, 0x2bb150 and four new functions; the tool's pair with BaseAnim(AnimType) is wrong	apache-proto-check-g25	2026-12-15
0x2c6690	0x287e60	PopBlend: callers agree 13 of 16; call place agrees in 9 of 19 SOCOM 1 call places; 23 of 29 paired calls common	apache-proto-check-g25	2026-12-15
0x2c7080	0x288720	CZSealBody::IsBlendInStack: callers agree (1 of 1); call place agrees in 7 of 7 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2c70e0	0x288780	ClearToBase: callers agree 10 of 15; call place agrees in 17 of 27 SOCOM 1 call places; 5 of 11 paired calls common	apache-proto-check-g25	2026-12-15
0x2c71f0	0x288960	ClearStack: the same loop (12 tries of PopBlend until the stack size is at most the argument) and the same flag stores (top +0x2e and +0x305 become +0x2a and +0x3a5); the IsLandingFromFall test and the CBody::PopBlend branch are gone; most SOCOM 1 callers now inline it, BindAnimSet, PostCheckDIDown and CTPlay::Tick still call it	apache-proto-check-g25	2026-12-15
0x2c7320	0x288b30	GetStance: callers agree 20 of 39; call place agrees in 16 of 33 SOCOM 1 call places; 1 of 4 paired calls common	apache-proto-check-g25	2026-12-15
0x2c7420	0x288c60	GetSpeedState: callers agree (3 of 3); call place agrees in 3 of 3 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2c74a0	0x288d80	CObjAnims::GetObjAnim: at its call place in Action (after GetAnimationNode, before PushBlend)	apache-proto-check-g25	2026-12-15
0x2c7510	0x288dd0	~CObjAnims: at its call place in ~CZSealBody (after ~CAiPath); the vector_pod helpers it calls are per-type copies (0x2c7680, 0x2c7670, 0x2c7630)	apache-proto-check-g25	2026-12-15
0x2c7630	new	vector_pod swap (exchanges three words); caller ~CObjAnims	apache-proto-check-g25	2026-12-15
0x2c7670	new	clears the word at +4 (vector_pod size); caller ~CObjAnims	apache-proto-check-g25	2026-12-15
0x2c7680	new	vector_pod constructor (zeroes three words, returns this); caller ~CObjAnims	apache-proto-check-g25	2026-12-15
0x2c76a0	0x288e90	ConfigureAuxPartAnim: at its call place in PopBlend (call 7 of 40, after Representative) and in PushBlend's tail block on both sides	apache-proto-check-g25	2026-12-15
0x2c7a10	0x289220	SetPartAsGear: callers agree 4 of 7; call place agrees in 2 of 9 SOCOM 1 call places; 2 of 2 paired calls common	apache-proto-check-g25	2026-12-15
0x2c7ac0	0x2892d0	SetupGear: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 2 of 2 paired calls common	apache-proto-check-g25	2026-12-15
0x2c7b70	0x289320	SetupEyes: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 8 of 8 paired calls common	apache-proto-check-g25	2026-12-15
0x2c7fa0	0x289420	AddItem: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 4 of 6 paired calls common	apache-proto-check-g25	2026-12-15
0x2c8100	0x2894d0	AddItem: callers agree (1 of 1); 5 of 7 paired calls common	apache-proto-check-g25	2026-12-15
0x2c82d0	0x2895c0	AddDIPolys: callers agree (1 of 1); 3 of 3 paired calls common	apache-proto-check-g25	2026-12-15
0x2c8450	0x289740	GetMaxXMotion: callers agree (2 of 2); call place agrees in 2 of 2 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2c8500	0x2897e0	GetMaxZMotion: callers agree (2 of 2); call place agrees in 2 of 2 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2c85b0	0x289880	SetMaxMotion: callers agree (1 of 1); 6 of 10 paired calls common	apache-proto-check-g25	2026-12-15
0x2c86f0	0x289a20	MixAnims: callers agree (2 of 2); call place agrees in 8 of 8 SOCOM 1 call places; 17 of 19 paired calls common	apache-proto-check-g25	2026-12-15
0x2c8bb0	0x289ef0	RefPointY: missed pair; at its call place in AlignForClimb; looks the anim up by type (0x318db0 instead of AnimId/GetAnimById) and returns the ref point's y (+0x50) when the flag bit at +0x4a is set, else 0, as SOCOM 1 returned the y of the matching list entry	apache-proto-check-g25	2026-12-15
0x2c8bf0	0x289f80	RefPoint: missed pair; at RefPoint's call places in CheckDILadder and AlignForClimb; the same contract (anim, out point; returns 1 when found, else copies a default point and returns 0); the point now comes from the anim record (+0x4c..+0x54, flag bit at +0x4a) instead of the body's list at +0xe94/+0xe98	apache-proto-check-g25	2026-12-15
0x2c8c60	0x28a020	BindAnimSet(AnimSet*): 13 of 15 paired calls common; 9 of SOCOM 1's 13 callers now reach it through the new wrapper 0x2c8db0, which supplies the default arguments	apache-proto-check-g25	2026-12-15
0x2c8db0	new	BindAnimSet(AnimSet*) wrapper with the default arguments (1, 0); 17 callers, 9 of them paired with SOCOM 1 callers of BindAnimSet	apache-proto-check-g25	2026-12-15
0x2c8dc0	0x28a210	BindAnimSet(const char*): caller CTSetAnimSet::Tick on both; the same strcmp loop over the anim set names, then BindAnimSet(AnimSet*); the vector access goes through the new iterator helpers 0x2b59f0..0x2b5ab0	apache-proto-check-g25	2026-12-15
0x2c8ee0	new	sets the anim variant (+0x12c6) through 0x2ba6e0 when the argument is not negative; caller 0x2a0bf0; the tool's pair with GetAnimByType is wrong	apache-proto-check-g25	2026-12-15
0x2c8f10	0x28a330	AnimSetup: missed pair; called by the CZSealBody constructor between WepWaitOn and AddDIPolys; BodyAddAnim, the anim set name loop (strcmp) and BindAnimSet, then Top, Begin and Snap as SOCOM 1	apache-proto-check-g25	2026-12-15
0x2c9130	0x28c530	FirePosAnim: callers agree 1 of 1; call place agrees in 1 of 1 SOCOM 1 call places; 0 of 4 paired calls common	apache-proto-check-g25	2026-12-15
0x2c9270	new	FirePosAnim wrapper with the current item (+0xf7d); caller PushBlend	apache-proto-check-g25	2026-12-15
0x2c9280	new	first-person anim for the weapon class (RifleFPAnim or PistolFPAnim); caller Tick_0	apache-proto-check-g25	2026-12-15
0x2c92f0	0x28c5f0	GpAnim: callers agree (1 of 1); call place agrees in 1 of 2 SOCOM 1 call places; 1 of 2 paired calls common	apache-proto-check-g25	2026-12-15
0x2c9370	new	character-type name map setup (0x2c9520, string find and find_or_insert); caller CCharacterType::Open	apache-proto-check-g25	2026-12-15
0x2c9430	0x28c720	BodyId: callers agree 3 of 8; call place agrees in 2 of 9 SOCOM 1 call places; 6 of 11 paired calls common	apache-proto-check-g25	2026-12-15
0x2c9520	new	body-part name id map: find_or_insert in the map 0x5be5a0, seeded with skel_root, rifle, pistol, grenade, weapon, rifle_out; callers BodyId, SetupEyes, AddItem (two), 0x2c9370, CMission::Init	apache-proto-check-g25	2026-12-15
0x2c96f0	0x28c8e0	GetDynamics: callers agree 6 of 7; call place agrees in 5 of 6 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2d5ec0	0x2abe70	ApplyFall: PostCheckDIDown is its only caller on both sides; the same calls in order (Top, IsFalling, GetMaterial, GetSeal) and the constant 0x3a83126f	apache-proto-check-g25	2026-12-15
0x2d62f0	new	velocity and anim helper (IsBaseAnim three times, UseVelY, Top); caller Tick_0	apache-proto-check-g25	2026-12-15
0x2d8170	0x297ca0	__vector_deleter<CharacterDynamics::CCameraParams> constructor: identical bytes; caller agrees (1 of 1)	apache-proto-check-g25	2026-12-15
0x2d8290	0x297d50	CZSealBody::ReleaseLadder: callers agree 4 of 5; call place agrees in 2 of 7 SOCOM 1 call places; 1 of 1 paired calls common	apache-proto-check-g25	2026-12-15
0x2d84a0	0x297f00	CanClimbWall: callers agree (1 of 1); call place agrees in 1 of 2 SOCOM 1 call places; 4 of 4 paired calls common	apache-proto-check-g25	2026-12-15
0x2d8510	new	material/type bits test on a node record (no calls); caller PostComputeNextPosition	apache-proto-check-g25	2026-12-15
0x2d8580	0x297f70	CanClimbLadder: callers agree (1 of 1); call place agrees in 2 of 2 SOCOM 1 call places; 1 of 1 paired calls common	apache-proto-check-g25	2026-12-15
0x2d85e0	0x297ff0	HandleBombDefuse: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2d85f0	0x298000	AttemptBombDefuse: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 1 of 1 paired calls common	apache-proto-check-g25	2026-12-15
0x2d8910	0x2982f0	RemoteDropMPBomb: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 6 of 6 paired calls common	apache-proto-check-g25	2026-12-15
0x2d8a50	0x2983f0	HandlePickupMPBomb: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 1 of 1 paired calls common	apache-proto-check-g25	2026-12-15
0x2d8b10	0x298470	HandlePickupAck: callers agree (2 of 2); call place agrees in 2 of 2 SOCOM 1 call places; 28 of 28 paired calls common	apache-proto-check-g25	2026-12-15
0x2d9090	0x298900	CheckForAmmoPickups: callers agree (1 of 1); 3 of 3 paired calls common	apache-proto-check-g25	2026-12-15
0x2d93d0	0x298bb0	CanPickupNetItem: callers agree (2 of 2); call place agrees in 1 of 2 SOCOM 1 call places; 7 of 7 paired calls common	apache-proto-check-g25	2026-12-15
0x2d9580	0x298d40	CreateNetAmmoPickup: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 17 of 29 paired calls common	apache-proto-check-g25	2026-12-15
0x2d9800	0x2990c0	CreateNetWeaponPickup: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 10 of 11 paired calls common	apache-proto-check-g25	2026-12-15
0x2d99b0	0x299340	HandleKiller: callers agree 7 of 12; call place agrees in 8 of 8 SOCOM 1 call places; 5 of 5 paired calls common	apache-proto-check-g25	2026-12-15
0x2d9c10	0x299890	PickupItem: callers agree (2 of 2); call place agrees in 2 of 2 SOCOM 1 call places; 12 of 14 paired calls common	apache-proto-check-g25	2026-12-15
0x2da000	0x299c10	HandlePickupEquip: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 3 of 3 paired calls common	apache-proto-check-g25	2026-12-15
0x2da120	0x299d00	DropItem: callers agree (2 of 2); call place agrees in 2 of 3 SOCOM 1 call places; 16 of 18 paired calls common	apache-proto-check-g25	2026-12-15
0x2da490	0x29a0a0	~CZFTSWeapon: slot +8 of the CZFTSWeapon vtable on both sides (SOCOM 2 0x5555c0, SOCOM 1 0x48a990); calls ~CZWeapon and __dl as SOCOM 1	apache-proto-check-g25	2026-12-15
0x2da530	new	drops a satchel pickup on death ("Satchel", FindAuxNode, GetItemIndex, ftsGetAltitudeApprox, CreateInstance); caller CSealCtrlAi::OnDeath	apache-proto-check-g25	2026-12-15
0x2da7c0	0x29a120	DropAmmo: callers agree (2 of 2); call place agrees in 1 of 3 SOCOM 1 call places; 21 of 29 paired calls common	apache-proto-check-g25	2026-12-15
0x2daa90	0x29a4d0	DropAllItems: callers agree 2 of 5; call place agrees in 1 of 5 SOCOM 1 call places; 3 of 6 paired calls common	apache-proto-check-g25	2026-12-15
0x2dab90	0x29a610	FindRandomDamageAnim: the same call sequence (GetStance, BaseState twice, three anim tests, Top twice, three anim tests, rand) and the same pair of table globals; its callers changed with the damage rework: UpdateHealth calls it now instead of the per-location Damage functions	apache-proto-check-g25	2026-12-15
0x2db010	0x29a940	FindRandomDeathAnim: callers agree 3 of 4; call place agrees in 3 of 5 SOCOM 1 call places; 5 of 14 paired calls common	apache-proto-check-g25	2026-12-15
0x2db260	new	random death or flinch anim pick from the anim tables (rand twice); callers FindRandomDeathAnim, WeaponHitAnim, 0x2bb6d0, 0x2bd1a0, 0x2c4e40, 0x2894e0	apache-proto-check-g25	2026-12-15
0x2db470	new	HandleStunDamage wrapper (one stun type); caller HandleSmokeAndGas	apache-proto-check-g25	2026-12-15
0x2db4c0	new	HandleStunDamage wrapper (another stun type); caller HandleSmokeAndGas	apache-proto-check-g25	2026-12-15
0x2db510	0x29adb0	SetupDefaultArmor: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2db5e0	0x29ae80	SetupKevlarArmor: callers agree (1 of 1)	apache-proto-check-g25	2026-12-15
0x2db6b0	0x29af50	SetupKevlarInsertArmor: callers agree (1 of 1)	apache-proto-check-g25	2026-12-15
0x2db780	0x29b3c0	HandleGrenadeExplosion: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 18 of 23 paired calls common	apache-proto-check-g25	2026-12-15
0x2dc1d0	0x29c660	RemoteWeaponDamageNonVictim: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 1 of 1 paired calls common	apache-proto-check-g25	2026-12-15
0x2dc1e0	0x29c670	RemoteWeaponDamageVictim: callers agree (2 of 2); call place agrees in 2 of 2 SOCOM 1 call places; 13 of 17 paired calls common	apache-proto-check-g25	2026-12-15
0x2dc4f0	0x29cba0	GetMPStats: callers agree (1 of 1); 1 of 1 paired calls common	apache-proto-check-g25	2026-12-15
0x2dc510	0x29cbc0	ReportWeaponHitDamage: callers agree 1 of 6; call place agrees in 1 of 1 SOCOM 1 call places; 5 of 5 paired calls common	apache-proto-check-g25	2026-12-15
0x2dc6d0	new	anim push helper (ClearToBase, PushBlend, 0x20bca0, 0x2c57d0); caller 0x2c4e40	apache-proto-check-g25	2026-12-15
0x2dc770	new	knock-down on a ladder or in place (ResetGear, AbortWeaponChange, GetLadderByIndex, ClearToBase, PushBlend, 0x2c57d0); callers 0x2bb6d0 and 0x2c4e40	apache-proto-check-g25	2026-12-15
0x2dc910	new	tail call to DropAllItems; callers 0x2dc770 and WeaponHitAnim	apache-proto-check-g25	2026-12-15
0x2dc920	0x29cd10	WeaponHitAnim: callers agree 3 of 17; call place agrees in 4 of 8 SOCOM 1 call places; 26 of 68 paired calls common	apache-proto-check-g25	2026-12-15
0x2dd520	0x29d980	CheckForRegionTrigger: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 5 of 5 paired calls common	apache-proto-check-g25	2026-12-15
0x2dd600	0x29da60	GetHeadParams: callers agree (4 of 4); call place agrees in 2 of 4 SOCOM 1 call places; 1 of 2 paired calls common	apache-proto-check-g25	2026-12-15
0x2dd6f0	0x29db40	GetNeckPosW: slot +0x30 of the CZSealBody vtable on both sides; reads the neck part, moved from +0x290 to +0x33c with the other body parts (+0xac)	apache-proto-check-g25	2026-12-15
0x2dd750	0x29dc10	GetHeadPosW: slot +0x34 of the CZSealBody vtable on both sides; reads the head part, moved from +0x28c to +0x338 (+0xac)	apache-proto-check-g25	2026-12-15
0x2dd7b0	0x29dce0	GetTargetPosW: slot +0x38 of the CZSealBody vtable on both sides; reads the target part, moved from +0x294 to +0x340 (+0xac)	apache-proto-check-g25	2026-12-15
0x2dd810	0x29ddb0	CZSealBody::CreateFootprint: callers agree (1 of 1); call place agrees in 2 of 2 SOCOM 1 call places; 7 of 7 paired calls common	apache-proto-check-g25	2026-12-15
0x2dd940	0x29ded0	HandleBloodDrip: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 7 of 7 paired calls common	apache-proto-check-g25	2026-12-15
0x2ddb00	0x29e090	HandleSealStep: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 16 of 16 paired calls common	apache-proto-check-g25	2026-12-15
0x2ddf00	0x29e490	HandleFootfallSound: callers agree (1 of 1); call place agrees in 2 of 2 SOCOM 1 call places; 1 of 1 paired calls common	apache-proto-check-g25	2026-12-15
0x2de130	0x2b3080	~__vector_deleter<CZDecalDef>: callers agree 2 of 3; call place agrees in 3 of 3 SOCOM 1 call places; 1 of 2 paired calls common	apache-proto-check-g25	2026-12-15
0x2de190	0x29e6c0	std::swap(__vector_deleter<CZDecalDef>&, ...): caller agrees (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2de1d0	new	tail call to 0x2f0360; caller UninitDatabaseHandles	apache-proto-check-g25	2026-12-15
0x2de1e0	0x29e780	__vector_deleter<CZDecalDef> constructor: identical bytes; call place agrees in 1 of 2 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2de200	new	per-entry flinch anim reader (NAME, PISTOL_NAME, FindAnimType, SetPistolAnim); split out of ReadFlinchAnimations	apache-proto-check-g25	2026-12-15
0x2de360	new	per-entry death anim reader (as 0x2de200); split out of ReadDeathAnimations	apache-proto-check-g25	2026-12-15
0x2de4c0	new	per-entry teammate death anim reader (as 0x2de200); split out of ReadTeammateDeathAnimations	apache-proto-check-g25	2026-12-15
0x2de620	0x29e7a0	ReadFlinchAnimations: callers agree 1 of 1; call place agrees in 6 of 6 SOCOM 1 call places; 4 of 19 paired calls common	apache-proto-check-g25	2026-12-15
0x2de7f0	0x29ed10	ReadDeathAnimations: callers agree 1 of 1; call place agrees in 6 of 6 SOCOM 1 call places; 4 of 19 paired calls common	apache-proto-check-g25	2026-12-15
0x2de9c0	0x29f270	ReadTeammateDeathAnimations: callers agree 1 of 1; call place agrees in 6 of 6 SOCOM 1 call places; 4 of 19 paired calls common	apache-proto-check-g25	2026-12-15
0x2deb90	0x29f7d0	~vector<AnimType>: registered by the same six __arraydtor functions and __sinit_anim.cpp (7 of 7 callers agree)	apache-proto-check-g25	2026-12-15
0x2dec00	0x29f830	__vector_deleter<AnimType> constructor: identical 20 bytes, next to the paired ~vector<AnimType> on both sides; SOCOM 1's caller AnimSet::Load no longer constructs one, SOCOM 2's caller is __sinit_anim.cpp	apache-proto-check-g25	2026-12-15
0x2dec20	0x29f850	InitDeathAndFlinchAnimations: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 6 of 6 paired calls common	apache-proto-check-g25	2026-12-15
0x2deda0	0x29f950	ReadDeathAndFlinchAnims: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 20 of 20 paired calls common	apache-proto-check-g25	2026-12-15
0x2df1e0	0x29fd50	InitDatabaseHandles: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 1 of 1 paired calls common	apache-proto-check-g25	2026-12-15
0x2df1f0	0x29fd60	InitDecalHandles: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places; 13 of 13 paired calls common	apache-proto-check-g25	2026-12-15
0x2df470	0x2a0010	HandleWeaponEvent: the weapon-event callback registered and removed by the same three functions on both sides (Uninit_ReInitDatabaseHandles, UninitDatabaseHandles, ReInitDatabaseHandles); its list_deleter helpers are inlined	apache-proto-check-g25	2026-12-15
0x2df590	0x2a0170	TickStun: callers agree (1 of 1); call place agrees in 1 of 1 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x2df740	0x2a03b0	HandleStunDamage: at its call place in HandleGrenadeExplosion (after Sub, before GetSoundByName); SOCOM 1's HandleStunFromHit callers became the two new wrappers 0x2db470 and 0x2db4c0	apache-proto-check-g25	2026-12-15
0x2df8c0	new	raises the float at +0xfdc + 4*index (index below 8) to the argument, sets +0xfd4, calls virtual +0x50 of the controller; caller 0x3e6710	apache-proto-check-g25	2026-12-15
0x2df940	0x2a0620	HudUpdateViewCone: callers agree (1 of 1)	apache-proto-check-g25	2026-12-15
0x2df9c0	0x2a0690	UpdateHealth: at its call places in RemoteWeaponDamageVictim, HandleDamage and HandleGrenadeExplosion; it now calls FindRandomDamageAnim; 4 of 6 paired calls common	apache-proto-check-g25	2026-12-15
0x2dfc30	new	location damage setter: stores a float for a DAMAGE_LOCATION (+0xff8 + 4*location) when it changes and calls UpdateHealth (death types 0, 3, 5); called six times (locations 0, 3, 5, 4, 2, 1) by IncrementalUpdateRemoteSeal at the places of SOCOM 1's six Set*Damage(int)	apache-proto-check-g25	2026-12-15
0x2dfcb0	new	location damage (float, float, DAMAGE_LOCATION): a switch over six locations, ResolveDamage into the per-location armour and health arrays (+0xff8.., +0x1000..), location 0 recurses into 3; merges SOCOM 1's DamageBody/RLeg/LLeg/LArm/RArm(float, float), whose hit-animation part moved to UpdateHealth; callers HandleGrenadeExplosion, RemoteWeaponDamageVictim, 0x2dfe40; the tool's pair with DamageBody(float, float) is wrong	apache-proto-check-g25	2026-12-15
0x2dfe40	new	location damage from a projectile (CZProjectile*, DAMAGE_LOCATION): GetDamage, GetArmorPierce, ReportWeaponHitDamage, the location damage 0x2dfcb0, stats and kill handling; HandleDamageNonExplosive calls it six times where SOCOM 1 called the six Damage*(CZProjectile*); the tool's pair with DamageLLeg(CZProjectile*) is wrong	apache-proto-check-g25	2026-12-15
0x2e0160	0x2a3230	AbortWeaponChange: called by WeaponHitAnim on both sides and by FlingBody's body (SOCOM 2 0x2bb6d0) as SOCOM 1's FlingBody called it; the RePose/ChangeToRifleMode steps became PostChangeWeapon calls; 3 of 20 paired calls common	apache-proto-check-g25	2026-12-15
0x2e03a0	0x2a3580	PostChangeWeapon: callers agree 2 of 2; call place agrees in 2 of 4 SOCOM 1 call places; 2 of 5 paired calls common	apache-proto-check-g25	2026-12-15
0x2e0780	0x2a3770	ChangeWeapon: caller agrees; 19 of 56 paired calls common; RePose (0x2ba5b0), PostChangeWeapon, ChangeToRifleMode and ChangeToPistolMode at matching places; two parts split out to 0x2e0e50 and 0x2e0fe0	apache-proto-check-g25	2026-12-15
0x2e0e50	new	weapon-change anim part (four PushBlend, 0x20b240, "aimpoint", "firepoint"); split out of ChangeWeapon	apache-proto-check-g25	2026-12-15
0x2e0fe0	new	weapon-change anim part (BindAnimSet, two PushBlend, "aimpoint", "firepoint"); split out of ChangeWeapon	apache-proto-check-g25	2026-12-15
0x2e1150	new	anim start (IsBaseAnim twice, Top, two PushBlend); caller 0x28b6a0	apache-proto-check-g25	2026-12-15
0x2e1250	new	anim start (IsBaseAnim twice, Top, BindAnimSet wrapper, two PushBlend); caller 0x28bb10	apache-proto-check-g25	2026-12-15
0x2e1360	0x2a4b20	ChangeToRifleMode: calls ReParentToRifle and SetPartAsGear as SOCOM 1 (its vector_pod helpers became 0x20b240); ChangeWeapon calls it on both sides; its twin ChangeToPistolMode (0x2e14d0) calls ReParentToPistol	apache-proto-check-g25	2026-12-15
removed	0x2f2f30	__vector_imp<CAiMap::scanline>::operator[]: inlined; HandleEvent's block holds new map calls	apache-proto-check-g25	2026-12-15
removed	0x2f2f50	CAiMap::IsValidLoc: inlined; HandleEvent's block holds new map calls	apache-proto-check-g25	2026-12-15
removed	0x2f2fa0	CanHearAttenuatedExplosionEvent: gone; the new 0x32e5c0 has its role in the split-out 0x32ccf0 (map locations, CanSeeLine, no rand)	apache-proto-check-g25	2026-12-15
0x32d070	0x2f0bd0	HandleEvent: callers agree (1 of 1); call place agrees in 2 of 2 SOCOM 1 call places; 62 of 103 paired calls common	apache-proto-check-g25	2026-12-15
0x32e5c0	new	hearing attenuation between two map locations (distance, indoor test 0x299320, CanSeeLine, factors 0.75 and 0.5); callers HandleEvent and 0x32ccf0; takes the role of SOCOM 1's CanHearAttenuatedExplosionEvent (reworked, not paired)	apache-proto-check-g25	2026-12-15
0x32e790	0x2f30e0	EventTick: callers agree (2 of 2); 9 of 12 paired calls common	apache-proto-check-g25	2026-12-15
0x32e9b0	0x2f33c0	SetAiEvent: callers agree (3 of 3); call place agrees in 3 of 3 SOCOM 1 call places	apache-proto-check-g25	2026-12-15
0x333950	0x2f8470	DoHandSignal: callers agree 4 of 5; call place agrees in 4 of 4 SOCOM 1 call places; 3 of 3 paired calls common	apache-proto-check-g25	2026-12-15
0x333b00	0x2f8600	InitHandSignals: first call of ReInitDatabaseHandles on both sides	apache-proto-check-g25	2026-12-15
0x333bf0	0x2f8910	CHandSignal constructor: the element constructor that __sinit_seal_handsig.cpp passes to __construct_array on both sides (the array shrank from 12 elements of 8 bytes to 6 of 6)	apache-proto-check-g25	2026-12-15
0x54dcd0	0x484ff0	__sinit_seal_aievent.cpp: constructs and registers one CSTable(0, 1024) on both sides	apache-proto-check-g25	2026-12-15
0x54df60	0x485280	__sinit_seal_handsig.cpp: one CSTable(0, 1024) registered, then the CHandSignal array through __construct_array on both sides (12 x 8 bytes in SOCOM 1, 6 x 6 in SOCOM 2)	apache-proto-check-g25	2026-12-15
```
