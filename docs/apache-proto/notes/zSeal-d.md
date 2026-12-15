# zSeal, list d: seal_sensors, seal_env, seal_anim, seal_create, seal_squirm

Checker `apache-proto-check-g24`, 2026-12-15. The list `gamez/zSeal`, letter d, has 269 uncertain rows
and 15 sampled deviating rows (13 of them also uncertain), 271 rows in all. Its owner ranges are
seal_sensors.cpp (0x3001f0-0x304060, 0x33d240-0x33fd10, initialiser 0x54d6e0), seal_env.cpp
(0x2e14d0-0x2f08e0, 0x2fe960-0x2fe9e0, 0x54d2a0), seal_anim.cpp (0x2b31f0-0x2b4f00, 0x2d5a50, 0x54c9f0),
seal_create.cpp (0x2d3c60-0x2d5880, 0x54ce40) and seal_squirm.cpp (0x331ff0-0x3328a0, 0x54ddf0). The
rows were checked by call places in paired callers, paired calls in common, vtable slots read through
RTTI, function-pointer load order (CCoreState::Init, BlendOverlayPreTick), static-initialiser table
position, file-name strings and small-function bodies, with Ghidra read-only. 265 rows are settled
below: 136 pairs (126 confirmed, 1 exact, 9 corrected or missed), 104 new and 25 removed. The three
visibility rows that list a settled (0x33c660, 0x33cc40, 0x33cdd0) are not repeated; one exact row
(0x303de0) stays unsure.

## What changed

- **The DiIntersect pool left seal_sensors.cpp.** SOCOM 1's seal_sensors initialiser built the pool
  and registered `~CDiPool` 0x2c5680; ComputeVisibility, SampleCellCover, `PostTick(float, void*)` and
  `PrePostTick(float, void*)` were in the same unit. In SOCOM 2 these sit at 0x33c660..0x33da30 and use
  the statics of the initialiser 0x54e070 (list a: ai_target's unit, file string "ent_dipool.h"), which
  registers `~CDiPool` 0x33d8e0. The seal_sensors initialiser 0x54d6e0 no longer builds the pool, and
  CSealCtrlAi::SensorTick no longer calls ComputeVisibility.
- **New class CAiGroup** (RTTI names `CAiGroup::action`, `act_camera`, `act_zanim`, `act_anim`,
  `act_sound`; vtables 0x554ed0, 0x554eb0, 0x554ef0, 0x554f10, 0x554f30 with the destructor at +8, the
  tick at +0xc and the stop at +0x10). Groups of seals play scripted actions (camera, zanim, anim,
  sound). They are made by the new zanim command `ai::GROUP` (Parse 0x30f620, Begin 0x30f040, Tick
  0x30ef10, End 0x30ee00, registered by CSealCtrlAi::RegisterCommands), kept in a static list at
  0x5c1f10 (the block of the initialiser 0x54e1e0, which registers the list destructor 0x340170),
  updated at the end of CSealCtrlAi::PreTick(float, void*) by 0x33f9f0 (remove_if 0x33fd10 with the predicate
  0x33f870), and released by ReleaseDatabaseHandles or when a member is hit (OnWeaponHit,
  OnWeaponEvent). The code runs 0x33dc90..0x33fd10 and on past the list's range.
- **Newer MSL helpers.** SOCOM 1's shared `compressed_pair_imp`, `generic_iterator`, `tail`,
  `~__list_deleter` and `CAiRange::GetIndex` helpers are inlined (removed). SOCOM 2 has small helpers
  per list instead: 0x302c30..0x302db0 for the DiPool list, 0x303d20..0x303e00 for PreTick's list,
  0x33eb30..0x33ebe0 for the group lists. The CZDecalDef deleter's empty element loops are dropped
  (`clear` 0x2f0360 is two instructions), and `~__vector_deleter<AnimType>` is inlined into
  `~vector<AnimType>`.
- **AI pickup sensing** is new: 0x302100 (with 0x3017b0, 0x301e70, 0x301f90) walks the pickup list
  from CSealCtrlAi::SensorPreTick.
- **Ladders** gained grab, release and climb code with network messages (0x2ea1d0, 0x2ea3d0,
  0x2ea4c0, 0x2eaa70). PreClimbLadderDown 0x2adae0 is 0x2ea6b0, reworked (376 against 664 bytes).
- **Weapons and damage.** A second weapon model at +0x380 (guess) has its own parent-to-thigh and
  parent-to-hand code (0x2e1630..0x2e1900). HandleDamageNonExplosive calls one function (0x2dfe40) six
  times where SOCOM 1 called six per-part Damage* functions. The encumbrance code is gone:
  SetMoveWeaponEncumbMod and CZKit::GetTotalEnc are removed, and PostSetupItems calls a new kit function
  (0x2fe960) at that place.
- **CZSealBody fields moved**: +0x174/+0x178 to +0x208/+0x20c, +0x33c to +0x40c, and the reticule DI
  +0x320 to +0x3f0 (GetReticuleSeal, CacheReticuleSeal, GetReticuleDi).
- **seal_create** registers a new zanim command "RESET_BODY_PARTS" (0x2d57d0, parse 0x2d5730 with the
  "seal_create.cpp" string, tick 0x2d56a0).
- **seal_anim**: AnimPop is now called by Animate and by 0x2b4e60 (AnimPush then AnimPop), GetRootPos
  is gone, and 0x2b4ea0 wraps AnimSet::BaseAnim for about 225 call places.

## The 0.70 line

Committed pairs of this list, by the tool's similarity (sampled rows that are also uncertain rows counted
once):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 42 | 40 | 2 (0x33f9f0 0.281, 0x33fd10 0.283) |
| 0.30 to 0.50 | 47 | 45 | 2 (0x2fe960 0.305, 0x303d70 0.333) |
| 0.50 to 0.70 | 40 | 38 | 2 (0x303dd0 0.571, 0x2f0370 0.606) |
| 0.70 and above, sampled | 2 | 2 | 0 |
| 0.70 and above, other list rows (2 exact, 1 unsure) | 3 | 2 | 0 (0x303de0 undecided) |
| all committed pairs in the list's ranges (cross-check) | 166 | 159 | 6 (0x303de0 undecided) |

Below the line 123 of 129 pairs are right (95%). The deviating pairs below the line are 117 of 119
right (98%); the unsure pairs are only 6 of 10. The 32 committed pairs outside the list (18 deviating,
14 exact) all agree by vtable slot, call place, calls in common or table position.

## How the tool did

- **Deviating pairs below the line hold up even at very low similarity**: HandleDamageNonExplosive
  0.094, InitLookAnims 0.073 (48 unrolled calls became a loop of 4), ComputeDeltaLookQuat 0.073,
  CSealCtrlAi::SensorTick 0.058 and PerturbAimVector 0.016 are all confirmed by call place or vtable
  slot.
- **Wrong pairs (6)**:
  - small list helpers paired by position across the rewritten MSL: 0x303d70 is `end()`, 0x303dd0 is a
    {pointer, float} constructor (both new), 0x33f9f0 is the CAiGroup update and 0x33fd10 its remove_if;
  - a destructor paired with the wrong template instance: 0x2f0370 is the CZDecalDef deleter 0x2b3080,
    not the AnimType one;
  - a new function at a removed one's place in a single caller: 0x2fe960 (a CZKit function, called with
    the kit; SOCOM 1 passed the kit's seal at +0x820 to SetMoveWeaponEncumbMod).
- **Missed pairs (9)**, mostly where the call now goes through a new wrapper or caller, or the function
  moved to another unit: CSealAnim::CSealAnim 0x2b3270 (its StartEngine call place agrees), AnimPop
  0x2b4780, PreClimbLadderDown 0x2ea6b0, `insert<AnimType>` 0x2ef330 (through the new per-entry
  readers), `clear<CZDecalDef>` 0x2f0360 (through the jump 0x2de1d0), the CZDecalDef deleter 0x2f0370,
  `__list_deleter::erase` 0x303e10 and `insert` 0x303f50 (PreTick's list), `~CDiPool` 0x33d8e0.
- **New and removed**: 107 new rows hold 8 missed pairs and 99 really new functions; 30 removed rows
  hold 7 missed pairs, 3 rows list a settled and 20 really removed functions (12 of them inlined MSL
  helpers or one-line constructors).
- **Owner ranges from wrong or moved pairs**: seal_env 0x2fe960-0x2fe9e0 comes from the wrong
  SetMoveWeaponEncumbMod pair; seal_sensors 0x33d240-0x33fd10 comes from PostTick and PrePostTick, which
  moved with the pool, plus the two wrong unsure pairs; seal_anim 0x2d5a50 comes from SetVertical, which
  moved (see Open questions).

## Conflicts

None. No row of this list is settled differently in `settled-pairs.tsv` or in the notes of lists a, b
and c.

## Open questions

- **0x33d240..0x33da30** (PostTick and PrePostTick(float, void*), their list helpers 0x33d4d0..0x33d590,
  0x33d8c0, `~CDiPool` 0x33d8e0, 0x33da30) use the statics of 0x54e070 and belong in that unit (list a:
  ai_target), not in seal_sensors.cpp. The unowned 0x33d4d0 and 0x33d4e0 go with PostTick.
- **The CAiGroup unit.** No file-name string; only the RTTI names. The block of 0x54e1e0
  (0x5c1ed0..0x5c1f20) is used by 0x33f8c0..0x33fa70 and it registers 0x340170, so the group-list code
  (with the unowned 0x33fa70) is in 0x54e1e0's unit. Whether 0x33da50..0x33f8b0 (the CSealCtrlAi
  member initialiser 0x33da50, the action classes, the group tick) is the same unit or the unit of the
  CSTable-only initialiser 0x54e190 (list a's guess) cannot be told from the code: the two parts call
  each other directly (0x33f870 to 0x33dfa0, 0x33f840 to 0x33e880 and 0x33e910, 0x33fa70 to 0x33ea00).
  A name such as `ai_group.cpp` would be invented.
- **0x2d5880..0x2d62f0.** After seal_create's last pair (GetSeal 0x2d5820) come the unowned new
  0x2d5880, SetVertical 0x2d5a50 (SOCOM 1: seal_anim.cpp), ApplyFall 0x2d5ec0 (SOCOM 1: seal_env.cpp)
  and the new 0x2d62f0, all body-motion code calling the BaseAnim wrapper. No file-name strings. They
  are either the tail of seal_create.cpp or a new unit; the tool's seal_anim owner for 0x2d5a50 only
  follows the (right) SetVertical pair.
- **0x2fe960 and 0x2fe9e0** are CZKit code next to Setup2XAmmo and PostSetupItems: seal_kit.cpp, not
  seal_env.cpp.
- **0x302f60** (new CCoreState tick callback) sits in seal_sensors' range but uses globals in
  seal_ai.cpp's static block (0x5be370..0x5be404); by position it stays in seal_sensors.cpp.

## Still unsure

- 0x303de0 / 0x2c5650 (exact, identical copy): the same 16-byte `compressed_pair_imp` constructor, but
  SOCOM 1's copy is called by `__list_deleter::insert` (whose SOCOM 2 copy 0x303f50 does not call it)
  and SOCOM 2's by PreTick; with other identical copies the twin cannot be told. Not settled.
- The roles given to the CAiGroup functions and to 0x2e1630/0x2e1790 (a second weapon model) are read
  from their calls and fields; the class and member names are not recoverable.

## Hints for other checkers

- AnimSetup 0x28a330 is 0x2c8f10 (missed pair): caller the CZSealBody constructor; BodyAddAnim, strcmp,
  BindAnimSet, RTStack Top, Begin, AnimPush/AnimPop through 0x2b4e60, Snap.
- HandleSliding 0x259400 is 0x291e90 (missed pair): its call place in ComputeNextPosition agrees; it
  calls SealGetAltitude (its only SOCOM 2 caller), PushBlend, PopBlend and the BaseAnim wrapper; 1388
  against 1236 bytes.
- 0x2de130 is `~vector<CZDecalDef>` 0x29e720 (the seal_env initialiser registers it at 0x29e720's place;
  it calls the deleter 0x2f0370, then delete); its pair with `~__vector_deleter<CZDecalDef>` 0x2b3080
  is wrong (0x2b3080 is 0x2f0370, settled here).
- 0x2de1d0 (new) is a jump to `clear` 0x2f0360 at clear's place in UninitDatabaseHandles; 0x2de200,
  0x2de360 and 0x2de4c0 (new) read one entry each (NAME / PISTOL_NAME, FindAnimType, `insert<AnimType>`
  0x2ef330) at insert's places in ReadFlinch-, ReadDeath- and ReadTeammateDeathAnimations.
- 0x2dfe40 (paired with `DamageLLeg(CZProjectile*)`) is called six times by HandleDamageNonExplosive
  at the places of DamageBody, DamageHead, DamageLArm, DamageRArm, DamageLLeg and DamageRLeg: probably
  one merged per-part function; check the pair and the five removed siblings.
- The `ai::GROUP` command (seal_tasks range): Parse 0x30f620, Begin 0x30f040, Tick 0x30ef10, End
  0x30ee00, registered between `ai::GOTO` and `ai::HOLD`.
- CMission::Close calls Particle::Close where SOCOM 1 called delete and DestroyAimAnims.
- 0x255040 (new) is a batch matrix transform (count in a3) used by ai::LineTo at _TransformPoint's
  places.

## Settled pairs

```
release	prototype	basis	checker	date
0x2b31f0	0x279750	CSealAnim::~CSealAnim: its call place in CGame::StopEngine agrees; frees with the "seal_anim.cpp" file name as SOCOM 1 does	apache-proto-check-g24	2026-12-15
0x2b3270	0x2797b0	CSealAnim::CSealAnim: its call place in CGame::StartEngine agrees and it allocates with the "seal_anim.cpp" file name as SOCOM 1 does; the tool left both sides unpaired	apache-proto-check-g24	2026-12-15
0x2b33a0	0x277480	CZSealBody::Post: its call place in PostTick agrees; 3 of 3 paired calls common	apache-proto-check-g24	2026-12-15
0x2b34a0	0x2779d0	CZSealBody::ConfigureWeaponAnim: its call place in Animate agrees (after RTList::Begin, before AnimPush)	apache-proto-check-g24	2026-12-15
0x2b3680	0x277ce0	CZSealBody::SavePartPoses: 2 of 2 SOCOM 1 callers agree (FinishWeaponChange, BlendOverlayPreTick); 20 of 21 paired calls common	apache-proto-check-g24	2026-12-15
0x2b3790	0x277ec0	CZSealBody::BlendPartPoses: its call place in SmoothBlendWeights agrees; 20 of 21 paired calls common	apache-proto-check-g24	2026-12-15
0x2b38f0	0x2780f0	CZSealBody::SmoothBlendWeights: its only caller is CZSealBody::Tick on both sides; 10 of 10 paired calls common	apache-proto-check-g24	2026-12-15
0x2b3c40	0x2783f0	CSealAnim::AnimOverlay: its call place in CZSealBody::Animate agrees; 1 of 7 paired calls common	apache-proto-check-g24	2026-12-15
0x2b3ec0	0x2786f0	CSealAnim::CombineRotations: its call place in AnimBlend agrees; 1 of 3 paired calls common	apache-proto-check-g24	2026-12-15
0x2b4090	0x278870	CSealAnim::AnimBlend: its call place in CZSealBody::Animate agrees; 4 of 6 paired calls common	apache-proto-check-g24	2026-12-15
0x2b4780	0x278f60	CSealAnim::AnimPop: the same pop-and-write-part-poses loop (PNT3D::operator= inlined, the loop bound is now a global count); callers Animate and 0x2b4e60 (AnimPush then AnimPop), which AnimSetup 0x2c8f10 calls where SOCOM 1's AnimSetup called AnimPop; SOCOM 1's other caller ReadMotionRdr is gone	apache-proto-check-g24	2026-12-15
0x2b4850	0x279050	CSealAnim::AnimPush: 1 of 3 SOCOM 1 callers agree (CZSealBody::Animate); 4 of 6 paired calls common	apache-proto-check-g24	2026-12-15
0x2b4c10	new	look rotation helper (CQuat Mul, Apply, Exp, OuterProduct, Scale); caller Tick_0 between CLook::LookTick and GetLookDir	apache-proto-check-g24	2026-12-15
0x2b4e60	new	runs AnimPush then AnimPop 0x2b4780 on the global CSealAnim (gp-0x6450); caller AnimSetup 0x2c8f10	apache-proto-check-g24	2026-12-15
0x2b4ea0	new	wrapper of AnimSet::BaseAnim (84 bytes) used at about 225 call places across the body code (zAnim list b)	apache-proto-check-g24	2026-12-15
0x2b4f00	0x2794a0	CZSealBody::Animate: its call place in Tick_0 agrees; 11 of 17 paired calls common	apache-proto-check-g24	2026-12-15
0x2d3c60	0x294780	CZSealBody::RemoteRespawn: 2 of 2 SOCOM 1 callers agree (PostMortemPreTick, CMPExitState::Tick); 13 of 13 paired calls common	apache-proto-check-g24	2026-12-15
0x2d44c0	0x294d90	CZSealBody::DoRespawn: its call place in PostMortemPreTick agrees; 6 of 13 paired calls common	apache-proto-check-g24	2026-12-15
0x2d4620	0x295060	CZSealBody::CreateRemoteSeal: its call place in CZSealState::RemoteSealCreationCallback agrees; 7 of 25 paired calls common	apache-proto-check-g24	2026-12-15
0x2d4790	0x2953f0	CZSealBody::GetCharacter: 8 of 11 SOCOM 1 callers agree (CZSealState::UpdateLocalSeal, CSealCtrlAi::PlayAiSound, CSealCtrlAi::ConfirmAiState, ...)	apache-proto-check-g24	2026-12-15
0x2d4960	0x2955a0	CZSealBody::Create: 2 of 2 SOCOM 1 callers agree (ftsCreateSeal, NetworkPlayerCreate); 9 of 9 paired calls common	apache-proto-check-g24	2026-12-15
0x2d4ae0	0x2956f0	CZSealBody::ReCreate: 2 of 2 SOCOM 1 callers agree (RemoteRespawn, DoRespawn); 13 of 15 paired calls common	apache-proto-check-g24	2026-12-15
0x2d4de0	0x295940	CZSealBody::PostCreateSeal: 2 of 3 SOCOM 1 callers agree (Create, ReCreate); 28 of 37 paired calls common	apache-proto-check-g24	2026-12-15
0x2d5310	new	helper of CZSealBody::Create: 18 calls of the small new setters 0x258b10..0x258c20	apache-proto-check-g24	2026-12-15
0x2d54f0	0x295f10	CZSealBody::FindGear: its call places in SetupGear agree	apache-proto-check-g24	2026-12-15
0x2d55b0	0x296020	CZSealBody::PreCreateSeal: 2 of 3 SOCOM 1 callers agree (Create, ReCreate); 5 of 5 paired calls common	apache-proto-check-g24	2026-12-15
0x2d56a0	new	tick of the new zanim command RESET_BODY_PARTS (CZAnim::GetNode, dynamic_cast, 0x20ac70)	apache-proto-check-g24	2026-12-15
0x2d5730	new	parse of the new zanim command RESET_BODY_PARTS (calloc with the "seal_create.cpp" file name)	apache-proto-check-g24	2026-12-15
0x2d57d0	new	registers the zanim command "RESET_BODY_PARTS" through CZAnimMain::AddCmd; caller HUDRegisterCommands	apache-proto-check-g24	2026-12-15
0x2d5880	new	body-anim helper (464 bytes, calls the BaseAnim wrapper 0x2b4ea0); caller ProcessQueuedAltitude; owner open (see the note)	apache-proto-check-g24	2026-12-15
0x2d5a50	0x277610	CZSealBody::SetVertical: its call place in PostComputeNextPosition agrees (after the CPnt3D Add, before CQuat::ToMatrix); 6 of 12 paired calls common	apache-proto-check-g24	2026-12-15
0x2e14d0	0x2a4cd0	CZSealBody::ChangeToPistolMode: 1 of 2 SOCOM 1 callers agree (BlendOverlayPreTick); 0 of 5 paired calls common	apache-proto-check-g24	2026-12-15
0x2e1630	new	weapon-to-thigh-as-gear code for a second weapon model at +0x380 (guess from the field next to the pistol's) (0x20b240, SetPartAsGear), the counterpart of ParentPistolToRThighAsGearCallback (+0x384); caller PushBlend	apache-proto-check-g24	2026-12-15
0x2e16f0	new	direct-call version of 0x2e1630 (0x20b240); caller 0x2bd5e0	apache-proto-check-g24	2026-12-15
0x2e1790	new	weapon-to-hand code for a second weapon model at +0x380 (guess, as 0x2e1630) (0x20b240), the counterpart of ParentPistolToRHandCallback; callers BlendOverlayPreTick and PushBlend	apache-proto-check-g24	2026-12-15
0x2e1840	0x2a4e70	ParentPistolToRThighAsGearCallback: BlendOverlayPreTick loads the two pistol callbacks in the same order on both sides; same +0x384 pistol model field	apache-proto-check-g24	2026-12-15
0x2e1900	new	direct-call version of 0x2e1790 (0x20b240); caller 0x2bd5e0	apache-proto-check-g24	2026-12-15
0x2e19a0	0x2a4f40	ParentPistolToRHandCallback: BlendOverlayPreTick loads the two pistol callbacks in the same order on both sides; same +0x384 pistol model field	apache-proto-check-g24	2026-12-15
0x2e1a50	new	jump to 0x2f0cf0 (uses the "projectile" string) with a0 + 0x600; caller Reload	apache-proto-check-g24	2026-12-15
0x2e1a60	0x2a5000	CZSealBody::IsClimbing: its call place in CZKit::Reload agrees (after IsReloading, before CanDoAction)	apache-proto-check-g24	2026-12-15
0x2e1b10	0x2a5100	CZSealBody::IsChangingWeapons: its call place in CWeaponSel::HudTick agrees	apache-proto-check-g24	2026-12-15
0x2e1c20	0x2a51d0	CZSealBody::IsReloading: 3 of 3 SOCOM 1 callers agree (CanFire, CanDoAction, CZKit::Reload); 9 of 9 paired calls common	apache-proto-check-g24	2026-12-15
0x2e1f20	0x2a5400	CZSealBody::CanFire: 7 of 8 SOCOM 1 callers agree (CSealCtrlAi::FireWhenReady, CSealCtrl::SampleActionAvailable, IsReadyToFire, ...); 11 of 15 paired calls common	apache-proto-check-g24	2026-12-15
0x2e22c0	0x2a5800	CZSealBody::CanUsePickup: its call place in CSealCtrl::TickPickups agrees; 2 of 3 paired calls common	apache-proto-check-g24	2026-12-15
0x2e23b0	0x2a58c0	CZSealBody::Reload: 1 of 2 SOCOM 1 callers agree (CZKit::Reload); 7 of 12 paired calls common	apache-proto-check-g24	2026-12-15
0x2e27b0	0x2a5b80	CZSealBody::AimWeapon: 2 of 2 SOCOM 1 callers agree (WeaponsTick, CRemoteCtrl::PreTick); 2 of 4 paired calls common	apache-proto-check-g24	2026-12-15
0x2e2870	new	returns whether the word at +0xebc is non-zero; caller CSealCtrl::PerformProximityActions	apache-proto-check-g24	2026-12-15
0x2e2880	new	proximity-action test (CZKit::IsUsingScope, IsUsingBinocs, CanDoAction); caller CSealCtrl::PerformProximityActions	apache-proto-check-g24	2026-12-15
0x2e2980	0x2a5c50	CZSealBody::CanUseBodyCarry: its call place in CSealCtrl::PerformProximityActions agrees; 5 of 5 paired calls common	apache-proto-check-g24	2026-12-15
0x2e2bc0	0x2a5e50	CZSealBody::CanChangeItem: 2 of 2 SOCOM 1 callers agree (CSealCtrl::PreTick, CWeaponSel::OnOpen); 2 of 2 paired calls common	apache-proto-check-g24	2026-12-15
0x2e2cb0	0x2a5f10	CZSealBody::CanZoom: its call place in CSealCtrl::PreTick agrees; 5 of 9 paired calls common	apache-proto-check-g24	2026-12-15
0x2e2f30	0x2a61e0	CZSealBody::CanUseRestraint: its call place in CSealCtrl::PerformProximityActions agrees; 8 of 13 paired calls common	apache-proto-check-g24	2026-12-15
0x2e3300	0x2a6580	CZSealBody::FindDeathAnimTypeCQB: its call place in CTPlay::Tick agrees; 1 of 1 paired calls common	apache-proto-check-g24	2026-12-15
0x2e33e0	0x2a6670	CZSealBody::CanUseCQB: 3 of 3 SOCOM 1 callers agree (CSealCtrl::PerformProximityActions, CSealCtrlAi::SensorPreTick, CAiSCQBAttack::Tick); 9 of 17 paired calls common	apache-proto-check-g24	2026-12-15
0x2e3700	0x2a69e0	CZSealBody::CanUseKnife: its call place in CSealCtrl::PerformProximityActions agrees; 8 of 11 paired calls common	apache-proto-check-g24	2026-12-15
0x2e3a20	0x2a6d50	CZSealBody::GetReticuleWeapon: its call place in CSealCtrl::TickPickups agrees; 9 of 10 paired calls common	apache-proto-check-g24	2026-12-15
0x2e3da0	0x2a70d0	CZSealBody::GetProximityMPBomb: its call place in CSealCtrl::TickPickups agrees; 3 of 3 paired calls common	apache-proto-check-g24	2026-12-15
0x2e3e60	0x2a7190	CZSealBody::GetReticuleAction: 7 of 10 SOCOM 1 callers agree (CSealCtrlAi::AllowCommand, CSealCtrl::TickMPBomb, CSealCtrl::OnActionButton, ...); 5 of 6 paired calls common	apache-proto-check-g24	2026-12-15
0x2e3fe0	0x2a72f0	CNodeAction::GetAction: 3 of 3 SOCOM 1 callers agree (CZSealBody::GetReticuleAction, CZSealBody::CheckDIShoot, CTMap::Tick); 3 of 3 paired calls common	apache-proto-check-g24	2026-12-15
0x2e4170	new	accessor returning the word at +0x94; callers GetReticuleAction, CNodeAction::GetAction, CheckDIShoot, CTMap::Tick	apache-proto-check-g24	2026-12-15
0x2e4180	0x2a73d0	CZSealBody::CacheReticuleSeal: the same body with the fields shifted (+0x174/+0x178/+0x33c -> +0x208/+0x20c/+0x40c), calls GetSeal; SOCOM 1's callers (OrdersMenu) are gone, the SOCOM 2 callers are new menu code 0x4f3730/0x4f3840	apache-proto-check-g24	2026-12-15
0x2e41f0	0x2a7440	CZSealBody::GetReticuleSeal: 6 of 9 SOCOM 1 callers agree (CSealCtrlAi::AllowCommand, CSealCtrl::AllowCommandFOLLOW, CSealCtrl::PerformProximityActions, ...); 1 of 1 paired calls common	apache-proto-check-g24	2026-12-15
0x2e4230	0x2a7480	CZSealBody::GetReticuleDi: the same one-instruction accessor (addiu v0,a0,800 -> 1008); the +0xd0 shift matches the reticule node field +0x33c -> +0x40c that GetReticuleSeal and CacheReticuleSeal read	apache-proto-check-g24	2026-12-15
0x2e4240	0x2a7490	CZSealBody::CheckDIShoot: its call place in CAppCamera::Tick agrees; 29 of 45 paired calls common	apache-proto-check-g24	2026-12-15
0x2e4d60	0x2a8200	GetCharacterHit: its call place in CZSealBody::CheckDIShoot agrees; 5 of 7 paired calls common	apache-proto-check-g24	2026-12-15
0x2e5120	0x2a8700	CZSealBody::GetNearestBlockingHit: its call place in IsStanceBlocked agrees; 4 of 5 paired calls common	apache-proto-check-g24	2026-12-15
0x2e53e0	0x2a8a40	CZSealBody::HandleDamage: its call place in OnWeaponHit agrees; 12 of 13 paired calls common	apache-proto-check-g24	2026-12-15
0x2e5760	0x2a8d40	CZSealBody::HandleDamageNonExplosive: its call place in HandleDamage agrees; SOCOM 1's six per-part Damage* calls became six calls of 0x2dfe40	apache-proto-check-g24	2026-12-15
0x2e5a60	0x2a8ef0	CZSealBody::HandleDamageExplosive: its call place in HandleDamage agrees; 9 of 10 paired calls common	apache-proto-check-g24	2026-12-15
0x2e5c70	0x2a90c0	CZSealBody::HandleFallingDamage: its call place in HandleLanding agrees; 7 of 9 paired calls common	apache-proto-check-g24	2026-12-15
0x2e60a0	new	integrates six floats (+0xff8..+0x100c += dt * +0x1010..+0x1024); caller the new 0x3e6710	apache-proto-check-g24	2026-12-15
0x2e6120	0x2a94d0	CZSealBody::HandleWepHit: its call place in PreTick agrees; 1 of 1 paired calls common	apache-proto-check-g24	2026-12-15
0x2e6130	0x2a94e0	CZSealBody::OnWeaponHit: its call place in CSealEx::OnWeaponHit agrees; 8 of 9 paired calls common	apache-proto-check-g24	2026-12-15
0x2e6490	0x2a97a0	CZSealBody::CanMarkNode: its call place in CZMarkList::AddNewMark agrees; 1 of 1 paired calls common	apache-proto-check-g24	2026-12-15
0x2e64f0	0x2a97f0	CZSealBody::PitchAnim: its call place in Tick_0 agrees; 18 of 28 paired calls common	apache-proto-check-g24	2026-12-15
0x2e6a90	0x2a9e10	CZSealBody::ApplyBlinkAnim: its call place in Tick_0 agrees; 3 of 5 paired calls common	apache-proto-check-g24	2026-12-15
0x2e6b60	0x2a9ed0	CZSealBody::ApplyEyeLookAnim: its call place in Tick_0 agrees; 3 of 5 paired calls common	apache-proto-check-g24	2026-12-15
0x2e6c30	0x2a9f90	CZSealBody::GetLookDir: 2 of 2 SOCOM 1 callers agree (Tick_0, CSealCtrl::ScanTick)	apache-proto-check-g24	2026-12-15
0x2e6c40	0x2a9fa0	CZSealBody::ApplyLookAnim: its call place in Tick_0 agrees; 8 of 12 paired calls common	apache-proto-check-g24	2026-12-15
0x2e6dc0	0x2aa0e0	CBlink::BlinkTick: its call place in CZSealBody::Tick_0 agrees; 6 of 6 paired calls common	apache-proto-check-g24	2026-12-15
0x2e6f00	0x2aa230	CBlink::Blink: its call place in CZSealBody::Tick_0 agrees; 4 of 4 paired calls common	apache-proto-check-g24	2026-12-15
0x2e6fb0	0x2aa2f0	CLook::LookTick: its call place in CZSealBody::Tick_0 agrees; 5 of 5 paired calls common	apache-proto-check-g24	2026-12-15
0x2e7060	0x2aa3a0	CLook::SetDir: 4 of 4 SOCOM 1 callers agree (CBlink::BlinkTick, CBlink::Blink, SetLookDir, ...); 3 of 4 paired calls common	apache-proto-check-g24	2026-12-15
0x2e7300	0x2aa5c0	CLook::SetLookDir: its call place in CZSealBody::SetLookDir agrees; 5 of 5 paired calls common	apache-proto-check-g24	2026-12-15
0x2e7a40	0x2aad90	CBlink::CBlink: its only caller is the CZSealBody constructor on both sides; 2 of 2 paired calls common	apache-proto-check-g24	2026-12-15
0x2e7b40	0x2aaeb0	CZSealBody::SetEyeLookDir: its call place in CLook::SetLookDir agrees; 9 of 10 paired calls common	apache-proto-check-g24	2026-12-15
0x2e7d30	0x2ab0f0	CZSealBody::InitLookAnims: its call place in SealInitCharacterDynamics agrees; SOCOM 1's 48 unrolled ComputeDeltaLookQuat calls are a loop of 4	apache-proto-check-g24	2026-12-15
0x2e7dc0	0x2ab7b0	GetLookQuat: its call place in CZSealBody::ApplyLookAnim agrees; 20 of 20 paired calls common	apache-proto-check-g24	2026-12-15
0x2e8010	0x2aba00	ComputeDeltaLookQuat: its call place in CZSealBody::InitLookAnims agrees; 5 of 5 paired calls common	apache-proto-check-g24	2026-12-15
0x2e8b00	0x2abb20	CZSealBody::RotateHead: 4 of 4 SOCOM 1 callers agree (FirstToThirdPersonTransition, ThirdToFirstPersonTransition, the CZSealBody constructor, ...); 1 of 1 paired calls common	apache-proto-check-g24	2026-12-15
0x2e8b90	0x2abbb0	CZSealBody::GetLookDirW: its call place in CZPlayerMapItem::TickSealCone agrees	apache-proto-check-g24	2026-12-15
0x2e8c20	0x2abc50	CZSealBody::HandleLanding: 1 of 2 SOCOM 1 callers agree (PostCheckDIDown); 2 of 6 paired calls common	apache-proto-check-g24	2026-12-15
0x2e8ea0	0x2ac150	CZSealBody::PostCheckDIDown: its call place in Tick agrees; 19 of 69 paired calls common	apache-proto-check-g24	2026-12-15
0x2e96e0	0x2ad0d0	CZSealBody::PreCheckDIDown: its call place in PreTick agrees	apache-proto-check-g24	2026-12-15
0x2e96f0	0x2ad0e0	CZSealBody::ProcessQueuedAltitude: its call place in PostPostTick agrees; 4 of 7 paired calls common	apache-proto-check-g24	2026-12-15
0x2e9af0	0x2ad2d0	CZSealBody::QueueAltitudeCheck: its call place in PostTick agrees; 5 of 5 paired calls common	apache-proto-check-g24	2026-12-15
0x2e9df0	0x2ad560	CZSealBody::SetWepHit: its call place in the CZSealBody constructor agrees	apache-proto-check-g24	2026-12-15
0x2e9e50	0x2ad5c0	CZSealBody::SetWallHit: its call place in PostComputeNextPosition agrees; 1 of 1 paired calls common	apache-proto-check-g24	2026-12-15
0x2e9fc0	0x2ad730	CZSealBody::CheckDILadder: its call place in PostCheckDILadder agrees; 3 of 6 paired calls common	apache-proto-check-g24	2026-12-15
0x2ea150	0x2ad960	CZSealBody::PostCheckDILadder: its call place in Tick agrees; 1 of 1 paired calls common	apache-proto-check-g24	2026-12-15
0x2ea1d0	new	ladder grab (CLadderList::GetLadderByIndex); callers ImpactFront and the network handlers 0x231a30 (registered by DMERegister) and 0x231a60	apache-proto-check-g24	2026-12-15
0x2ea3d0	new	ladder release (GetLadderByIndex, then the network send 0x231a60); callers 0x231b20, 0x231b70	apache-proto-check-g24	2026-12-15
0x2ea4c0	new	PreTick helper that runs the ladder-climb tick 0x2eaa70; caller CZSealBody::PreTick	apache-proto-check-g24	2026-12-15
0x2ea570	0x2ad9a0	CZSealBody::AlignForPickup: 3 of 3 SOCOM 1 callers agree (AlignToRestrainBuddy, AlignToStabBuddy, CrouchToPickupBuddy); 2 of 3 paired calls common	apache-proto-check-g24	2026-12-15
0x2ea6b0	0x2adae0	CZSealBody::PreClimbLadderDown: PopBlend calls it at the same place on both sides (after the SetPosition run, before the stack push); the same float constants 3eb1a9fc, bfb4bc6a, 404ccccd, 4137cac0; reworked (376 against 664 bytes, BaseAnim and ClearStack moved out); also called by the new ladder tick 0x2eaa70	apache-proto-check-g24	2026-12-15
0x2ea830	0x2add80	CZSealBody::AlignForClimb: its call place in ImpactFront agrees; 5 of 19 paired calls common	apache-proto-check-g24	2026-12-15
0x2eaa70	new	ladder-climb tick (2404 bytes: GetLadderByIndex, BuildMTW, matrix transforms, calls PreClimbLadderDown 0x2ea6b0); callers 0x2ea4c0 and the network push-blend handler 0x2c4e40	apache-proto-check-g24	2026-12-15
0x2eb3e0	0x2ae250	CZSealBody::ImpactFront: 2 of 2 SOCOM 1 callers agree (CanTraverse, CheckDIFwd1); 16 of 28 paired calls common	apache-proto-check-g24	2026-12-15
0x2eb9a0	0x2ae7a0	CZSealBody::HomingStep: its call place in Tick_0 agrees; 15 of 16 paired calls common	apache-proto-check-g24	2026-12-15
0x2ebfc0	0x2aed50	CZSealBody::HomingTick: its call place in Tick_0 agrees; 17 of 23 paired calls common	apache-proto-check-g24	2026-12-15
0x2ec5f0	new	edge-point helper (CPnt3D::Sub, IntersectStruct::GetIntersectedEdgePoints); callers PostComputeNextPosition, CheckAnim, PopBlend, SetWallHit, CanTraverse, CheckDIFwd1	apache-proto-check-g24	2026-12-15
0x2ec730	0x2af470	CZSealBody::PlaceLaterally: its call place in ImpactFront agrees; 10 of 10 paired calls common	apache-proto-check-g24	2026-12-15
0x2ec9b0	0x2af6f0	CZSealBody::CanTraverse: 2 of 2 SOCOM 1 callers agree (CanClimbWall, CanClimbLadder); 6 of 8 paired calls common	apache-proto-check-g24	2026-12-15
0x2ecf70	0x2afad0	CZSealBody::CanDoAction: 9 of 9 SOCOM 1 callers agree (OKToPeek, ChangeWeapon, Reload, ...); 18 of 29 paired calls common	apache-proto-check-g24	2026-12-15
0x2ed6d0	0x2b01e0	CZSealBody::CheckDIFwd1: its call place in Tick agrees; 3 of 10 paired calls common	apache-proto-check-g24	2026-12-15
0x2edac0	0x2b08a0	CZSealBody::SealGetAltitude: same calls (GetNode, CWorld::GetAltitudes, SealProcessAltitude), similarity 0.685; its SOCOM 2 caller 0x291e90 sits at HandleSliding's call place in ComputeNextPosition; the Tick call is gone	apache-proto-check-g24	2026-12-15
0x2edbe0	0x2b09d0	CZSealBody::HandleSmokeAndGas: its call place in SealProcessAltitude agrees; 3 of 5 paired calls common	apache-proto-check-g24	2026-12-15
0x2ede40	0x2b0d70	CZSealBody::HandleWater: its call place in SealProcessAltitude agrees; 17 of 17 paired calls common	apache-proto-check-g24	2026-12-15
0x2ee1b0	new	stance helper (1636 bytes, _close_enough twice); callers InStateCrouch and InStateStand	apache-proto-check-g24	2026-12-15
0x2ee820	0x2b1320	CZSealBody::SealProcessAltitude: 2 of 3 SOCOM 1 callers agree (ProcessQueuedAltitude, SealGetAltitude); 15 of 16 paired calls common	apache-proto-check-g24	2026-12-15
0x2eed10	0x2b17d0	CZSealBody::SealGetIntersect: 2 of 2 SOCOM 1 callers agree (CheckDIShoot, CheckDILadder); 4 of 6 paired calls common	apache-proto-check-g24	2026-12-15
0x2eef60	0x2b1a30	AccumulateWorldBounds: its call place in GetWorldBounds agrees; 2 of 4 paired calls common	apache-proto-check-g24	2026-12-15
0x2ef330	0x2b2480	vector_imp<AnimType>::insert: SOCOM 1's allocation-failure path (fprintf, abort, new, memmove/memcpy, delete; constants 7fffffff, 3fffffff); called by the new per-entry helpers 0x2de200, 0x2de360, 0x2de4c0 that sit at insert's call places in ReadFlinchAnimations, ReadDeathAnimations and ReadTeammateDeathAnimations (AnimSet::Load and Inherit now use vector_pod insert 0x18ada0)	apache-proto-check-g24	2026-12-15
0x2ef620	0x2b28f0	vector_imp<AnimType>::reserve: its call place agrees; 6 of 8 paired calls common (the compressed_pair helpers are inlined)	apache-proto-check-g24	2026-12-15
0x2ef730	0x2b1d90	vector_imp<CZDecalDef>::insert: 2 of 2 SOCOM 1 callers agree (CZSealBody::InitDecalHandles, CZMarkList::ReadBloodDecals); 6 of 8 paired calls common	apache-proto-check-g24	2026-12-15
0x2efc00	0x2b22b0	vector_imp<CZDecalDef>::reserve: its call place in CZSealBody::InitDecalHandles agrees; 6 of 8 paired calls common	apache-proto-check-g24	2026-12-15
0x2efda0	0x2b2aa0	vector_imp<zdb::IntersectStruct>::insert: its call place in CZSealBody::SealProcessAltitude agrees; 6 of 11 paired calls common	apache-proto-check-g24	2026-12-15
0x2f0360	0x2b3030	__vector_deleter<CZDecalDef>::clear: UninitDatabaseHandles calls it (through the new jump 0x2de1d0) at clear's place; SOCOM 1's empty element loop is dropped, only the store of zero to +4 remains	apache-proto-check-g24	2026-12-15
0x2f0370	0x2b3080	__vector_deleter<CZDecalDef>::~__vector_deleter: the same body with SOCOM 1's empty element loop dropped (size cleared, data deleted, this deleted when the flag is set); its caller 0x2de130 is ~vector<CZDecalDef> (registered by the seal_env initialiser at the place of SOCOM 1's 0x29e720); the tool's pair with the AnimType deleter is wrong	apache-proto-check-g24	2026-12-15
0x2f03e0	0x2b31f0	CZSealBody::UpdateAiMapLoc: CZSealBody vtable slot between ResetToInitialState and OnMissionStart on both sides; 14 of 18 paired calls common	apache-proto-check-g24	2026-12-15
0x2f08e0	0x2b36c0	ftmask_create: its call place in CTTeam::Parse agrees	apache-proto-check-g24	2026-12-15
0x2fe960	new	CZKit function (a0 is the kit): clears +0x89c, then for a kit item of type 151 stores its ammo's explosion damage there (0x2fdbe0, CZAmmo::GetExplosionDamage); caller PostSetupItems; the tool's pair with CZSealBody::SetMoveWeaponEncumbMod is wrong (different receiver and fields, SOCOM 1 passes the kit's seal at +0x820)	apache-proto-check-g24	2026-12-15
0x2fe9e0	new	jump to 0x2fe960; caller PostCreateSeal (passes the kit)	apache-proto-check-g24	2026-12-15
0x3001f0	0x2bf920	CSealCtrlAi::PerturbAimVector: CSealCtrlAi vtable slot +0x74 on both sides	apache-proto-check-g24	2026-12-15
0x300210	new	fire-accuracy factor (CZSealBody::GetStance, ai::is_moving, stance and movement factors); caller the new fire-parameter code 0x29f8f0	apache-proto-check-g24	2026-12-15
0x300390	0x2bfbd0	CSealCtrlAi::UpdateViewCone: vtable slot +0xa8 of CSealCtrlAi on both sides; 1 of 3 paired calls common	apache-proto-check-g24	2026-12-15
0x3004b0	0x2bfcd0	CSealCtrl::UpdateViewCone: vtable slot +0xa8 of CRemoteCtrl, CSealCtrl, CSealCtrlCopy, CSealCtrlSquirm on both sides; 3 of 3 paired calls common	apache-proto-check-g24	2026-12-15
0x300720	new	DiPool list insert wrapper (__list_deleter insert); callers _GetTargetPerception, PostTick(float, void*), 0x3e1c40	apache-proto-check-g24	2026-12-15
0x300750	new	DiPool list helper (88 bytes); callers _GetTargetPerception, 0x3e1c40	apache-proto-check-g24	2026-12-15
0x3007b0	new	DiPool list node allocate-and-unlink (new, __list_deleter erase); callers CSealCtrlAi::SensorPreTick, _GetTargetPerception, 0x3e1c40	apache-proto-check-g24	2026-12-15
0x300830	0x2c14a0	CSealCtrlAi::SensorTick: its call place in PostTick agrees; it still calls CSealCtrl::SensorTick, the ComputeVisibility call moved out	apache-proto-check-g24	2026-12-15
0x300860	0x2c1610	CSealCtrlAi::EnemyCallout: its call place in OnSetTargetVisible agrees; 8 of 8 paired calls common	apache-proto-check-g24	2026-12-15
0x300a60	0x2c1860	CSealCtrlAi::NotifyTargetDown: vtable slot +0xa0 of CSealCtrlAi on both sides	apache-proto-check-g24	2026-12-15
0x300a80	0x2c1880	CSealCtrl::SensorTick: 2 of 2 SOCOM 1 callers agree (PostTick, CSealCtrlAi::SensorTick); 1 of 5 paired calls common	apache-proto-check-g24	2026-12-15
0x301010	0x2c2150	CSealCtrl::OnSetTargetVisible: vtable slot +0xac of CRemoteCtrl, CSealCtrl, CSealCtrlCopy, CSealCtrlSquirm on both sides; 1 of 1 paired calls common	apache-proto-check-g24	2026-12-15
0x3011e0	0x2c2300	CSealCtrlAi::OnSetTargetVisible: vtable slot +0xac of CSealCtrlAi on both sides; 15 of 24 paired calls common	apache-proto-check-g24	2026-12-15
0x3015a0	0x2c2c10	CSealCtrl::SensorPreTick: its call place in PreTick agrees; 4 of 12 paired calls common	apache-proto-check-g24	2026-12-15
0x3017b0	new	pickup sensing for one pickup (CPickup::GetVisibleByUnit/SetVisibleByUnit, GetPosW, CTargetList::FindTarget, CZAmmo::GetExplosionRadius, AI state stack); caller 0x302100	apache-proto-check-g24	2026-12-15
0x301e70	new	pickup choice by kit item index (CZKit::GetItemIndex, 0x2f5a80, taskFindParam, 0x329740); caller 0x302100	apache-proto-check-g24	2026-12-15
0x301f90	new	ammo pickup check (CZAmmoPickupInstance::GetNumEntries/GetEntry, GetItemIndex, 0x329740); caller 0x302100	apache-proto-check-g24	2026-12-15
0x302100	new	pickup sensing loop over the CPickup list (GetFirst/GetNext, CanPushAiState, 0x3017b0, 0x301e70, 0x301f90); caller CSealCtrlAi::SensorPreTick	apache-proto-check-g24	2026-12-15
0x302260	0x2c3020	CSealCtrlAi::SensorPreTick: its call place in PreTick agrees (after GetAiState, before CheckStuck); 10 of 42 paired calls common, the pickup sensing moved to 0x302100	apache-proto-check-g24	2026-12-15
0x3026e0	new	__list_deleter insert wrapper; caller CSealCtrlAi::SensorPreTick	apache-proto-check-g24	2026-12-15
0x302710	0x2c1480	CDiPool::dir::dir: the same field stores (now with two arguments); 1 of 3 SOCOM 1 callers agree, a second (RegisterCanSee) is removed	apache-proto-check-g24	2026-12-15
0x302730	0x2c3c50	CSealCtrl::_GetTargetPerception: 2 of 2 SOCOM 1 callers agree (SensorPreTick, CSealCtrlAi::SensorPreTick); 1 of 13 paired calls common	apache-proto-check-g24	2026-12-15
0x302b60	0x2c3ff0	CSealCtrlAi::CloseDiPool: its call place in ReleaseDatabaseHandles agrees; the same list walk with SOCOM 2's per-list helpers	apache-proto-check-g24	2026-12-15
0x302c30	new	DiPool list erase-and-delete; callers CloseDiPool and ~CDiPool 0x33d8e0	apache-proto-check-g24	2026-12-15
0x302ce0	new	DiPool list iterator inequality; callers CloseDiPool, CleanupDiPool, PostTick, PrePostTick	apache-proto-check-g24	2026-12-15
0x302d00	new	DiPool list end(); callers as 0x302ce0	apache-proto-check-g24	2026-12-15
0x302d10	new	DiPool list iterator increment; callers as 0x302ce0	apache-proto-check-g24	2026-12-15
0x302d30	new	DiPool list insert wrapper (__list_deleter insert); callers CloseDiPool, PostTick(float, void*)	apache-proto-check-g24	2026-12-15
0x302d80	new	DiPool list iterator dereference; callers as 0x302ce0	apache-proto-check-g24	2026-12-15
0x302d90	0x2c41c0	list<CDiPool::dir*> iterator conversion: a one-word copy (now through an FPU register); CloseDiPool calls it on both sides	apache-proto-check-g24	2026-12-15
0x302da0	new	DiPool list begin(); callers as 0x302ce0	apache-proto-check-g24	2026-12-15
0x302db0	new	trivial DiPool list iterator constructor; callers CloseDiPool, CleanupDiPool, PostTick, PrePostTick	apache-proto-check-g24	2026-12-15
0x302dd0	0x2c41e0	CleanupDiPool: its call place in CSealCtrlAi::OnDeath agrees; 1 of 5 paired calls common	apache-proto-check-g24	2026-12-15
0x302f60	new	new CCoreState tick callback (640 bytes): CCoreState::Init loads it after CSealCtrlAi::PostTick and before CSnd::PostTick; uses globals in seal_ai.cpp's static block (0x5be370..0x5be404)	apache-proto-check-g24	2026-12-15
0x3031e0	0x2c4910	CSealCtrlAi::PreTick(float, void*): CCoreState::Init loads its address in the same order on both sides (after CSealUnit::TickAll); 18 of 44 paired calls common	apache-proto-check-g24	2026-12-15
0x303d20	new	insert wrapper of __list_deleter::insert 0x303f50; caller CSealCtrlAi::PreTick	apache-proto-check-g24	2026-12-15
0x303d50	new	list iterator inequality; caller CSealCtrlAi::PreTick	apache-proto-check-g24	2026-12-15
0x303d70	new	list end() (a1 + 4); caller CSealCtrlAi::PreTick; the tool's unsure pair with a generic_iterator constructor is wrong	apache-proto-check-g24	2026-12-15
0x303d80	new	list iterator increment; caller CSealCtrlAi::PreTick	apache-proto-check-g24	2026-12-15
0x303da0	new	insert wrapper of 0x303f50; caller CSealCtrlAi::PreTick	apache-proto-check-g24	2026-12-15
0x303dd0	new	{pointer, float} element constructor; caller CSealCtrlAi::PreTick; the tool's pair with a generic_iterator constructor is wrong	apache-proto-check-g24	2026-12-15
0x303df0	new	list iterator dereference; caller CSealCtrlAi::PreTick	apache-proto-check-g24	2026-12-15
0x303e00	new	list begin(); caller CSealCtrlAi::PreTick	apache-proto-check-g24	2026-12-15
0x303e10	0x2c53b0	__list_deleter::erase(first, last): the same node walk with delete; called by CSealCtrlAi::PreTick at the places of SOCOM 1's two inlined ~__list_deleter calls	apache-proto-check-g24	2026-12-15
0x303f50	0x2c54e0	__list_deleter::insert: the same allocation-failure path ("Memory allocation failure", fprintf, abort, new, delete); called through the new wrappers 0x303d20 and 0x303da0 at insert's places in CSealCtrlAi::PreTick	apache-proto-check-g24	2026-12-15
0x331ff0	0x2f7620	CSealCtrlSquirm::OnActionButton: vtable slot +0x78 of CSealCtrlSquirm on both sides; equal bytes	apache-proto-check-g24	2026-12-15
0x332040	0x2f7660	CSealCtrlSquirm::PreTick: vtable slot +0xc of CSealCtrlSquirm on both sides; 24 of 24 paired calls common	apache-proto-check-g24	2026-12-15
0x332710	0x2f7d60	CSealCtrlSquirm::Initalize: vtable slot +0x40 of CSealCtrlSquirm on both sides; 4 of 4 paired calls common	apache-proto-check-g24	2026-12-15
0x3328a0	0x2f7ee0	CSealCtrlSquirm::CSealCtrlSquirm: 2 of 2 SOCOM 1 callers agree (ftsCreateSeal, CZSealBody::NetworkPlayerCreate); 3 of 4 paired calls common	apache-proto-check-g24	2026-12-15
0x33d240	0x2c4340	CSealCtrlAi::PostTick(float, void*): CCoreState::Init loads its address in the same order on both sides (after TickPathPlanner); uses the DiIntersect pool statics	apache-proto-check-g24	2026-12-15
0x33d4d0	new	tests the word at +0x1c >= 0; caller PostTick(float, void*)	apache-proto-check-g24	2026-12-15
0x33d4e0	new	list erase wrapper (__list_deleter erase); caller PostTick(float, void*)	apache-proto-check-g24	2026-12-15
0x33d550	new	iterator copy; caller PostTick(float, void*)	apache-proto-check-g24	2026-12-15
0x33d560	new	list constructor wrapper; callers PostTick(float, void*) and the initialiser 0x54e070	apache-proto-check-g24	2026-12-15
0x33d590	new	list destructor (erase, delete); caller ~CDiPool 0x33d8e0	apache-proto-check-g24	2026-12-15
0x33d610	0x2c4690	CSealCtrlAi::PrePostTick(float, void*): CCoreState::Init loads its address in the same order on both sides (after CEntity::TickAll); uses the DiIntersect pool statics	apache-proto-check-g24	2026-12-15
0x33d8c0	new	sets bit 0 of the byte at +2; caller PrePostTick(float, void*)	apache-proto-check-g24	2026-12-15
0x33d8e0	0x2c5680	CDiPool::~CDiPool: registered as the pool's destructor by 0x54e070 as SOCOM 1's seal_sensors initialiser registers 0x2c5680; the same calls (~DiIntersect, free, list erase, delete); its file-name string is now "ent_dipool.h"	apache-proto-check-g24	2026-12-15
0x33da30	new	empty-list constructor (head, links, count); caller the initialiser 0x54e070	apache-proto-check-g24	2026-12-15
0x33da50	new	member initialiser of the CSealCtrlAi constructor (memset, rand, AI_FIREPARAMS::reset, CAiPath, CAiEvent and CAiTarget constructors, Rfloat set-up in SOCOM 1's constructor order); called right after CSealCtrl's constructor	apache-proto-check-g24	2026-12-15
0x33dc70	new	empty-list constructor (head and links); caller 0x33da50	apache-proto-check-g24	2026-12-15
0x33dc90	new	CAiGroup::act_camera destructor (vtable 0x554eb0 +8)	apache-proto-check-g24	2026-12-15
0x33dd10	new	CAiGroup action stop (+0x10 of the action, act_camera and act_zanim vtables): sets the state byte +0xc to 2	apache-proto-check-g24	2026-12-15
0x33dd20	new	CAiGroup member look set-up (CSealCtrl::SetLookPosW, SetLookTimer, ModifyLookFlags); caller 0x33dfa0	apache-proto-check-g24	2026-12-15
0x33df90	new	CAiGroup::action tick (+0xc of the base vtable 0x554ed0): sets the state byte +0xc to 2 and returns it	apache-proto-check-g24	2026-12-15
0x33dfa0	new	CAiGroup group tick (1068 bytes: formation offsets with sinf/cosf, taskFindParam, GetAiState, 0x33dd20, 0x33fed0); caller 0x33f870	apache-proto-check-g24	2026-12-15
0x33e3d0	new	CAiGroup cell-centre helper (CAiMaps::GetCellCenter); caller the ai::GROUP begin 0x30f040	apache-proto-check-g24	2026-12-15
0x33e480	new	CAiGroup resize of a vector<CAiMapLoc>; caller 0x30f040	apache-proto-check-g24	2026-12-15
0x33e500	new	clears the word at +0x40; caller 0x30f040	apache-proto-check-g24	2026-12-15
0x33e510	new	CAiGroup member list set-up (list constructor, 0x33ff60, 0x33f040); caller 0x30f040	apache-proto-check-g24	2026-12-15
0x33e580	new	CAiGroup member removal (0x329e70, 0x2a0b10, 0x33fca0, vector_pod<Ui>::erase); caller 0x33e880	apache-proto-check-g24	2026-12-15
0x33e6f0	new	CAiGroup member add (GetAiState, 0x329ea0, SetSleeping, SetSnoozing, taskFindParam, vector_pod<Ui>::insert, SetStance); caller 0x30f040	apache-proto-check-g24	2026-12-15
0x33e880	new	releases a seal from its group (0x33eaa0, 0x33fe00, CZAnim::Activate, 0x33e580); callers CSealCtrlAi::OnWeaponHit, OnWeaponEvent, 0x2afc90, 0x33f840	apache-proto-check-g24	2026-12-15
0x33e910	new	CAiGroup group destructor (~__vector_deleter<CAiMapLoc>, 0x33fe00, delete); callers 0x33f830, 0x33f840	apache-proto-check-g24	2026-12-15
0x33ea00	new	CAiGroup group constructor (0x340090); caller 0x33fa70	apache-proto-check-g24	2026-12-15
0x33eaa0	new	walks a group's member list with the helpers 0x33eb30..0x33ebe0 and applies 0x33eb80; caller 0x33e880	apache-proto-check-g24	2026-12-15
0x33eb30	new	iterator copy; caller 0x33eaa0	apache-proto-check-g24	2026-12-15
0x33eb40	new	iterator inequality; caller 0x33eaa0	apache-proto-check-g24	2026-12-15
0x33eb60	new	iterator increment (next link at +4); caller 0x33eaa0	apache-proto-check-g24	2026-12-15
0x33eb80	new	per-member step of 0x33eaa0 (84 bytes)	apache-proto-check-g24	2026-12-15
0x33ebe0	new	iterator dereference (node + 8); caller 0x33eaa0	apache-proto-check-g24	2026-12-15
0x33ebf0	new	creates a CAiGroup sound action (vtables 0x554ed0 and act_sound 0x554f30, CSnd::GetSoundByName, list insert); caller 0x30f040	apache-proto-check-g24	2026-12-15
0x33ecc0	new	CAiGroup::action destructor (vtable 0x554ed0 +8)	apache-proto-check-g24	2026-12-15
0x33ed30	new	creates a CAiGroup camera action (vtable act_camera 0x554eb0, list insert); caller 0x30f040	apache-proto-check-g24	2026-12-15
0x33ee30	new	creates a CAiGroup zanim action (vtable act_zanim 0x554ef0, CZAnimMain::GetAnim, list insert); caller 0x30f040	apache-proto-check-g24	2026-12-15
0x33eee0	new	creates a CAiGroup anim action (vtable act_anim 0x554f10, list insert); caller 0x30f040	apache-proto-check-g24	2026-12-15
0x33ef90	new	creates a CAiGroup sound action (second form: act_sound 0x554f30, GetSoundByName, list insert); caller 0x30f040	apache-proto-check-g24	2026-12-15
0x33f040	new	CAiGroup list clear (erase twice, delete); callers 0x33e510, 0x33fe00, 0x33fed0	apache-proto-check-g24	2026-12-15
0x33f150	new	CAiGroup::act_camera tick (+0xc): builds the camera matrix (sceVu0 rotations, 0x33f2b0, 0x33f3f0, CNode::SetMatrix)	apache-proto-check-g24	2026-12-15
0x33f2b0	new	camera look-at helper (Sub, Normalize twice, sceVu0OuterProduct); caller 0x33f150	apache-proto-check-g24	2026-12-15
0x33f3f0	new	camera position helper (CMatrix::Transform, Add); caller 0x33f150	apache-proto-check-g24	2026-12-15
0x33f500	new	CAiGroup::act_zanim tick (+0xc): CZAnim::Activate	apache-proto-check-g24	2026-12-15
0x33f580	new	CAiGroup::act_anim stop (+0x10): calls 0x2aee20	apache-proto-check-g24	2026-12-15
0x33f5c0	new	CAiGroup::act_anim tick (+0xc): CSealCtrlAi::PlayAnim, AnimIsPlaying	apache-proto-check-g24	2026-12-15
0x33f6e0	new	CAiGroup::act_sound stop (+0x10): CSndInstance::ReleaseSoundInstance	apache-proto-check-g24	2026-12-15
0x33f720	new	CAiGroup::act_sound tick (+0xc): CSndInstance::IsPlaying	apache-proto-check-g24	2026-12-15
0x33f830	new	jump to the group destructor 0x33e910; caller 0x33f940	apache-proto-check-g24	2026-12-15
0x33f840	new	group release and destroy (0x33e880, 0x33e910); caller 0x33f870	apache-proto-check-g24	2026-12-15
0x33f870	new	remove_if predicate of the group update: runs the group tick 0x33dfa0 and destroys finished groups (0x33f840); 0x33f9f0 passes its address to remove_if 0x33fd10	apache-proto-check-g24	2026-12-15
0x33f8c0	new	finds a group by id in the static group list (0x5c1f14/18); callers the ai::GROUP tick 0x30ef10 and 0x33fb10	apache-proto-check-g24	2026-12-15
0x33f940	new	releases all groups (0x33f830, list erase over 0x5c1f10..18); caller CSealCtrlAi::ReleaseDatabaseHandles	apache-proto-check-g24	2026-12-15
0x33f9e0	new	sets the global gp-0x7080 to 1; caller CSealCtrlAi::AcquireDatabaseHandles	apache-proto-check-g24	2026-12-15
0x33f9f0	new	CAiGroup update of all groups, called at the end of CSealCtrlAi::PreTick(float, void*): stores dt at gp-0x61d8 and runs remove_if 0x33fd10 with predicate 0x33f870 over the list 0x5c1f10/14; the tool's unsure pair with ~__list_deleter is wrong	apache-proto-check-g24	2026-12-15
0x33fa70	new	creates a CAiGroup group (new, constructor 0x33ea00, insert into the static list 0x5c1f10, vector_pod reserve); caller the ai::GROUP begin 0x30f040	apache-proto-check-g24	2026-12-15
0x33fd10	new	remove_if over the CAiGroup list: calls the predicate through a register (jalr) up to the first hit, then compacts with 0x3400b0; caller 0x33f9f0, which erases the tail with __list_deleter erase; the tool's unsure pair with __list_deleter::erase 0x2c53b0 (which is 0x303e10) is wrong	apache-proto-check-g24	2026-12-15
0x54d6e0	0x484990	__sinit_seal_sensors.cpp: static-initialiser table entry 79 on both sides, between seal_kit and seal_tasks; it no longer builds the DiIntersect pool (moved to 0x54e070)	apache-proto-check-g24	2026-12-15
0x54ddf0	0x4850e0	__sinit_seal_squirm.cpp: static-initialiser table entry 89 on both sides, between seal_aifollow and seal_ailines; same two calls	apache-proto-check-g24	2026-12-15
removed	0x277570	CZSealBody::GetRootPos: SOCOM 2's ApplyFall (1060 against 736 bytes) calls neither Propagate nor GetPosRaw at its place; GetPosRaw is now called only by AnimPush	apache-proto-check-g24	2026-12-15
removed	0x2a86e0	_TransformPoint: its three SOCOM 1 callers' partners call other code at its places (LineTo calls the new batch transform 0x255040, GetCharacterHit calls the new 0x20ce00); DrawLine is gone	apache-proto-check-g24	2026-12-15
removed	0x2a89d0	CZSealBody::SetMoveWeaponEncumbMod: the encumbrance code is gone (its callee CZKit::GetTotalEnc is removed); 3 of its 4 SOCOM 1 callers' partners call nothing at its place; PostSetupItems calls the new kit function 0x2fe960 there	apache-proto-check-g24	2026-12-15
removed	0x2a9da0	CZSealBody::DestroyAimAnims: the partners of its callers CMission::Close and ReOpen_Unload1 call nothing at its place (between DestroyDecalSet and CAiDodge::Destroy); the global aim-anim stack it freed is gone	apache-proto-check-g24	2026-12-15
removed	0x2b2280	compressed_pair_imp::first (CZDecalDef allocator): inlined; the partners of its callers vector_imp<CZDecalDef>::insert and reserve call nothing at its place	apache-proto-check-g24	2026-12-15
removed	0x2b2290	compressed_pair_imp::swap (CZDecalDef allocator): inlined; the partners of its callers vector_imp<CZDecalDef>::insert and reserve call nothing at its place	apache-proto-check-g24	2026-12-15
removed	0x2b28c0	compressed_pair_imp::first (AnimType allocator): inlined; reserve<AnimType> calls memcpy at its place, its other caller insert<AnimType> is 0x2ef330	apache-proto-check-g24	2026-12-15
removed	0x2b28d0	compressed_pair_imp::swap (AnimType allocator): inlined; reserve<AnimType> calls memcpy at its place, its other caller insert<AnimType> is 0x2ef330	apache-proto-check-g24	2026-12-15
removed	0x2b3010	compressed_pair_imp::swap (IntersectStruct allocator): inlined; the partner of its caller vector_imp<zdb::IntersectStruct>::insert calls nothing at its place	apache-proto-check-g24	2026-12-15
removed	0x2b3130	__vector_deleter<AnimType>::~__vector_deleter: inlined into ~vector<AnimType> 0x2deb90, which deletes the data directly; the tool's pair with 0x2f0370 (the CZDecalDef deleter) is wrong	apache-proto-check-g24	2026-12-15
removed	0x2b31d0	CQuat::CQuat(): seal_env's own empty constructor; SOCOM 2's seal_env initialiser passes body.cpp's 0x20b620 (settled new) to __construct_array at its four places	apache-proto-check-g24	2026-12-15
removed	0x2b31e0	compressed_pair_imp constructor (CZDecalDef allocator): inlined; the seal_env initialiser calls nothing at its place	apache-proto-check-g24	2026-12-15
removed	0x2c0cc0	CZSealBody::GetConcealment: inlined twice into ComputeVisibility(DiIntersect*, CTarget*) 0x33c660 (list a), which calls nothing at its places	apache-proto-check-g24	2026-12-15
removed	0x2c12c0	CSealCtrlAi::RegisterCanSee: the partner of its only caller CSealCtrlAi::HandleEvent calls nothing at its place	apache-proto-check-g24	2026-12-15
removed	0x2c4600	CAiRange::GetIndex: inlined; the partner of its caller PostTick(float, void*) calls nothing at its place	apache-proto-check-g24	2026-12-15
removed	0x2c4660	list_deleter generic_iterator conversion operator: inlined; PostTick(float, void*) uses the new per-list helpers at its place	apache-proto-check-g24	2026-12-15
removed	0x2c52c0	__list_deleter generic_iterator constructor: inlined; CSealCtrlAi::PreTick calls the new per-list helpers at its places; the tool's pair with 0x303d70 (an end() accessor) is wrong	apache-proto-check-g24	2026-12-15
removed	0x2c52d0	__list_deleter generic_iterator constructor: inlined; CSealCtrlAi::PreTick calls the new per-list helpers at its places; the tool's pair with 0x303dd0 (a pointer-and-float constructor) is wrong	apache-proto-check-g24	2026-12-15
removed	0x2c52e0	compressed_pair_imp::first: inlined; CSealCtrlAi::PreTick calls the new per-list helpers 0x303d20..0x303e00 at its places	apache-proto-check-g24	2026-12-15
removed	0x2c52f0	__list_deleter::tail: inlined; CSealCtrlAi::PreTick calls the new per-list helpers 0x303d20..0x303e00 at its places	apache-proto-check-g24	2026-12-15
removed	0x2c5300	__list_deleter::~__list_deleter: inlined into CSealCtrlAi::PreTick, which calls erase 0x303e10 directly at its two places; the tool's pair with the CAiGroup update 0x33f9f0 is wrong	apache-proto-check-g24	2026-12-15
removed	0x2c5370	CSnoozeBubble::Init: inlined; the partner of its caller CSealCtrlAi::PreTick calls nothing at its place	apache-proto-check-g24	2026-12-15
removed	0x2c5630	compressed_pair_imp::first: inlined into __list_deleter::insert 0x303f50	apache-proto-check-g24	2026-12-15
removed	0x2c5640	compressed_pair_imp::second: inlined into __list_deleter::insert 0x303f50	apache-proto-check-g24	2026-12-15
removed	0x2f7610	CSealCtrlSquirm::GetJumpFlag: its slot (the last, after SetTarget) is gone from every SOCOM 2 CSealCtrl-family vtable	apache-proto-check-g24	2026-12-15
```
