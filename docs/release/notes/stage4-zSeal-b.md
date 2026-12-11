# Stage 4: gamez/zSeal, part B (seal_body, seal_weapon)

Part B of gamez/zSeal: the rows of `src/gamez/zSeal/seal_body.cpp` (73 deviating, 15 new, 1
removed, 20 exact) and `seal_weapon.cpp` (18 deviating, 1 exact), their data rows, and in
`zseal.h` the members only these files need. Part A (`stage4-zSeal.md`, `-a2.md`) did seal.cpp
and CZSealBody, part C (`stage4-zSeal-c.md`) seal_kit.cpp and CZKit.
Worker `socom-release-stage4-w36`, 2026-12-04.

Second agent: `socom-release-stage4-check-k37`, 2026-12-05: one fault (FlingBody stored the upward push always where the release only raises it to a minimum), corrected and rechecked; the fall, landing and get-up logic, the crouch functions with every quadrant table, the buddy actions and all 15 new functions read in full, every float constant compared as a compiled word, the 37 unchanged rows; Tick_0's homing block (written with part D) re-read in full; two crouch members renamed (+0xe70 is the strafe throttle); four data pairs settled: matches the release.

Method: part C's helpers copied to `build/release/stage4-w36`: every deviating pair diffed with
branches, callees and data folded through the maps and registers folded (`dr.py`); every new
function and every function with a changed structure read in full in the release (listings
`*_r.txt`); the immediate constants of every deviating pair (`konst.py`), the global loads and
branch counts (`flags.py`), every difference accounted for below; for all 112 paired rows, exact
ones included, every string and data word they load compared by bytes (`strs.py`: 961
references, 7 strings and 514 words equal; the 15 differences are code addresses, the 10 new ones
the "rifle" string and the three reference points); the release callers of every new function
(`owner.py`). Float literals written to give the release's word under both roundings (`f9.py`,
docs/port/notes/float-constants.md). Ghidra not needed.

## Layouts

CZSealBody and CZKit unchanged (no fault found). One member added to CSealCtrl for DoWallStop:

| prototype | release | member | evidence |
|---|---|---|---|
| bits 17..31 `m_unused : 15` of the flag word +0x168 | +0x172 bit 1 (bit 17), `m_unused : 14` | `m_ai_no_wallstop` (new, guess) | DoWallStop reads it for an AI (0x27fea0); CSealCtrlAi::InitAiBrain sets it (0x274aec), GetDefaultRouteType clears it (0x26978c) (release) |

Data of the file: three new reference points (`CPnt3D`, filled by __sinit_seal_body.cpp,
0x483cc4 .. (release)): 0x469920 (5.27, -4.22, -3.26; the carry pickup's, AlignForPickup's former
BuddyPickupRefpoint 5.26 / -4.22 / -3.26 of seal_env.cpp), 0x469930 (-2.11, 0.64, -8.9; the
stab's), 0x469940 (4.49, 0, -4; the restraint's); names `s_pickupRefpoint`, `s_stabRefpoint`,
`s_restrainRefpoint` (guesses). __sinit also builds `newanims` with 16 entries (was 12).

## Deviating

The release calls ClearStack / ClearToBase where the prototype had their loops inline, and both
gained a 12-pop limit and a remote-landing case (below): Stand, Crouch, Prone, SetStanceIdle,
StandTurning, StandStill, Climb, ClimbOver, ClimbLadder(Down), SlideLadderDown, AbortPeek,
MoveControl, ProneControl, InStateCarrying, CrouchToPickupBuddyCallback, PutdownBuddy (marks say
"called (was inline)"). BodySetState is the virtual everywhere (it now NULL-tests the
controller): SetStance, Stand_0, Crouch_0, UpdatePeek, RePose and the buddy functions.

Source unchanged (members at the release's offsets, GetPosW the cached m_posW, IsCurrentBlend
inline), 33: AdrenalineIncr, Adrenaline, FindValidReticleGotoLoc, Recoil, Lower/RaiseBinoculars,
OKToJump, OKToStand, Jump, Prone_0, StanceChanged, CanCrouch, SetMovingChangeToPistol / Rifle,
AddBlendOverlay, CanInterrupt, GetThrowAnim, GetPutativeFirePointW, InStateClimbLadder, UpdatePeek
(its switch table @6226 0x469a30: the same six entries); seal_weapon's GetWeaponState, WepWaitOn /
Off, SetWeaponState, WeaponsTick, GetFirepointPos / Node, GetNodePos, SetAimDirR, CalcAimGoal,
SetAimPointW, UpdateAimParams, GetAP, GetFP, GetAimDot, CanAttainAim. Compiler only:
GetSpeedState, IsStopped, InStateHang (sqrt.s), PerformAction (IsCurrentBlend inline).

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x288960, 0x288780 | 0x27d1c0, 0x273490 | ClearStack, ClearToBase | at most 12 pops (then the top is returned, no reset); a remote seal alive and landing from a fall pops through CBody::PopBlend. ClearStack returns the last top in both executables (the port had void) | so |
| 0x287e60 | 0x27cbf0 | PopBlend | old top's IsDone(m_dT) asked, result unused; a top with an action node calls ResetGear; a remote live landing keeps its top; UpdatePosW after every node move; ReleaseLadder after ClimbOffLadder, Stand2Ladder reversed, falls (settled like ClimbOver) and LadderSlideLand; a landing clears the stack and pushes GetupForward01 / Backward01 (flag 0x2) when alive and local, BodySetState(8) when dead and remote | so |
| 0x287510 | 0x27c090 | PushBlend | a state 8 top lets a falling seal through; stunned blocks only while falling / landing (was always); LadderSlideLand cuts to one blend; falls, landings, JumpLaunch / Jump / JumpLand(Hard) ClearToBase; get-ups CBody::PopBlendTo(1); Jump keeps the air velocity; a landing stops the root blending; the network gets the reverse flag | so |
| 0x288b30 | 0x27d2a0 | GetStance | with flag a crouch reads as a stand while m_crouch_to_stand | so |
| 0x288ad0 | 0x27d240 | BodySetState | the controller NULL-tested | so |
| 0x286810 | 0x27b4d0 | SealAnim | a cycling top resets CrouchMoveControl's weights (-99); idle with the defuse set runs CheckRestoreAnimSet; an unknown state goes through ClearStack | so |
| 0x286430 | 0x27b130 | SmoothXZThrottles | a remote seal is not limited | so |
| 0x285de0 | 0x27ab70 | InStateStand | carrying while the top homes: time scale 0.25 only; defuse set: CheckRestoreAnimSet (inline); no UpdateQuadrant | so |
| 0x2852f0 | 0x27a250 | UpdateQuadrant | rewritten: axis tests \|x/z\| and \|z/x\| <= 0.839; between axes the quadrant by the previous one (a table per diagonal, was atan2 with widened bounds); @2633 0x43a3b0 removed | so |
| 0x284870 | 0x279740 | InStateCrouch | m_crouch_to_stand cleared / set on the fast move; a remote seal skips the CanCrouch stand-up; defuse: CheckRestoreAnimSet; UpdateQuadrant without snap; fast-move threshold 12.4 (was 10.36, of 14.8); both moves store pre_thr_fb / strafe; the crouch walk cuts with ClearToBase and gets the smoothed raw throttles | so |
| 0x2842e0 | 0x2792e0 | InStateProne | a remote seal skips the water / CanProneAim test (CanProneAimNow inline); defuse: CheckRestoreAnimSet | so |
| 0x283ad0 | 0x2788b0 | InStateCarried | UpdateQuadrant(strafe, fb, true) first | so |
| 0x282c60 | 0x277970 | CrouchMoveControl | rewritten: MoveControl's asin share, speed capped and scaled by GetTerrainMotionFactor, velocityFactor; one crouched set by the quadrant (back / left reversed); throttles and weights stored for Tick_0 | so |
| 0x283030 | 0x277d10 | MoveControl | speed scaled by GetTerrainMotionFactor | so |
| 0x2827c0 | 0x277300 | CheckAnim | the action node through ResetGear; a fall's landing and BuddyCarryBody wait while airborne; m_carry NULL-tested | so |
| 0x281890 | 0x2762d0 | Crouch_0 | the squared speed against 400 / 100 (same thresholds) | so |
| 0x280a00 | 0x275170 | PostFall | a remote seal does not land (dead: the state of the highest stand / crouch / prone blend); alive only the landing (flag 0x2), the get-up comes from PopBlend | so |
| 0x27fe60 | 0x2743f0 | DoWallStop | an AI stops unless m_ai_no_wallstop (was never); the action flag for players only | so |
| 0x27fa60 | 0x274030 | DropBody | also while stabbing / restraining; a stab victim falls backward | so |
| 0x27f650 | 0x273bd0 | FlingBody | DropBody inline; AbortWeaponChange (called), ClearToBase, ReleaseLadder; prone: ProneCover (@6575 0x452558 removed) and stunned (single player), no push; fall blend flag 0x2; push cap 100 (was 150); in-air velocity = the push alone, an upward push at least 50 x falloff (max), descent its negative; stunned also in network games | so |
| 0x27eb60 | 0x272e60 | RePose | remote live landing pops through CBody | so |
| 0x27b930 | 0x26ffd0 | Tick_0 | overlay tick -> FinishWeaponChange; wall-slide hit NULL-tested; restrained / stabbed bodies follow the partner's time (all need m_carry); the crouch weights split the velocity per quadrant; cycling homing via HomingStep and the end-of-homing test (0x27c138..0x27c488 (release); written with part D); carrying while homing keeps the root still; the early return needs m_carry; no CQBVictimFall root reset | so |
| 0x27b6e0 | 0x26fe50 | BlendOverlayPreTick | a dead body's overlay returned and cleared; after each Trigger SavePartPoses (while blending) and m_pose_blend_wt 0.4 | so |
| 0x27b0e0, 0x27b5a0 | 0x26f750, 0x26fdb0 | CrouchToPickupBuddy(Callback) | crouched: callback at fraction 3 (no delay); the buddy linked back; AlignForPickup gets 0x469920; the callback zeroes m_velM | so |
| 0x27ae90 | 0x26f530 | PickupBuddy | UpdatePosW of the buddy; the top's homing cleared | so |
| 0x27aae0 | 0x26f0f0 | DetachBody | the carrier's matrix and quat (no turn by the root); root pose and saved pose reset, Orient; unlinked after; m_get_new_altitude | so |
| 0x27a660 | 0x26ef00 | StabBuddy | DropAllItems first, always; UpdatePosW, root not blended; homing cleared; ClearToBase | so |
| 0x279ff0 | 0x26eb70 | RestrainBuddy | only an AI that CanPushAiState(RESTRAINED); push not critical, option bit 31 too; UpdatePosW, root not blended; homing cleared; ClearToBase | so |
| 0x279e80 | 0x26ea00 | Action | pushed forward (reversed unread); m_rifle not blended | so |
| 0x2d07e0, 0x2d0910 | 0x2bf240, 0x2bf340 | CanProneAim, UpdateAimDir | the player only, bound 0.422 (was 0.642); UpdateAimDir also when peeking from prone, aborts and restores the peek around the crouch | so |

## New and removed

| release | function | name | placement |
|---|---|---|---|
| 0x288720 | IsBlendInStack(AnimType) | the user's decision, row 148 | after ClearStack |
| 0x287500 | DMENetInit(s16, u8, CPnt3D *) -> 0 | row 147 (parameter types guessed) | after PushBlend |
| 0x287470, 0x2873e0, 0x287350, 0x2872c0 | IsFalling, IsLandingFromFall, IsJumping, IsLanding | rows 146 .. 143 | after DMENetInit, before IsCurrentBlend's fence |
| 0x285890, 0x285760 | RestoreAnimSet, CheckRestoreAnimSet (statics 0x48ca88 / 0x48ca8c / 0x48ca90) | rows 142, 141 | after StandTurning |
| 0x284800 | CanProneAimNow | row 140 (the sheet's "+0xf86 flag" is m_inwater) | before InStateProne |
| 0x27b620 | FinishWeaponChange() | row 139 | after BlendOverlayPreTick |
| 0x27aac0, 0x27a890 | StabBuddyCallback (free), AlignToStabBuddy | guess (sheet 2 row 367); row 138 | after RestoreCameraPosition |
| 0x27a650, 0x27a420 | RestrainBuddyCallback (free), AlignToRestrainBuddy | rows 137, 136 | after StabBuddy |
| 0x279bc0 | ResetGear | row 135 | after Action |

Removed: IsCurrentBlend (inlined; part A's mark, the fence now after the four predicates).

## Statics and data

- New: the reference points 0x469920 .. 0x469948, CheckRestoreAnimSet's zeros 0x48ca88 (in
  @2544's row) / 0x48ca8c / 0x48ca90, the "rifle" string 0x4699f0 (ResetGear).
- InStateCrouch's zero_turn @2675 0x474fbc <-> 0x48ca94 and InStateProne's @2728 0x474fc0 <->
  0x48ca98: exact pairs since the map's regeneration (k37); the marks' new / removed wording is
  now a plain comment.
- Removed: @2633 0x43a3b0 (UpdateQuadrant's bounds), @6575 0x452558 ("Prone cover").
- Size-only: running_pistol_throw, @2544, init$3280; @6226 (same table, padding after it).
- Compared by bytes: no string or constant changed (above). Exact pairs edited: none.

## Touched outside the part's files

- `zseal.h`: the 13 new declarations; ClearStack returns `CZBodyAnimBlend *`; FinishWeaponChange
  / CheckRestoreAnimSet signatures; AlignForPickup(refpoint, pos, dir); CSealCtrl
  `m_ai_no_wallstop`.
- `seal_env.cpp` (unworked): AlignForPickup takes the refpoint as its first argument (no mark;
  BuddyPickupRefpoint no longer read there).
- `seal.cpp` (part A): ComputeNextPosition calls IsFalling / IsLandingFromFall; KnifeAttack /
  ApplyRestraint call AlignToStabBuddy / AlignToRestrainBuddy; their marks reworded.
- `zFTS/fts_mission.cpp` (checked): _OnMissionComplete calls ResetGear; `fts_remote.cpp`:
  DMENetInitPacketHandler calls DMENetInit (comments reworded).

Lines of other notes this part finishes: stage4-zSeal.md:29, 30, 121, 306, 311, 317, 319, 321,
333, 339, 381; stage4-zSeal-a2.md:26, 51..53, 83, 84; stage4-zAnim.md:65, 228, 229, 255;
stage4-zBody.md:78, 113, 122..124, 132, 138; stage4-zEntity.md:209, 211, 225, 248;
stage4-zFTS.md:133, 239, 576 (DMENetInit); stage4-zWeapon.md:205, 206.

## Other parts must follow (by file)

- seal_env.cpp: AlignForPickup's release body (dir copied, levelled, normalised, negated);
  HomingStep 0x2ae7a0 for Tick_0's cycling homing (written with part D, 2026-12-05) and HomingTick's new
  a1 = 0; AbortWeaponChange 0x2a3230 (FlingBody's call is written now); WeaponHitAnim (counter +0x1170,
  AnimSet::m_restrained, calls IsFalling 0x29cfb4); IsFalling / IsLandingFromFall / IsJumping /
  IsLanding / IsBlendInStack / RestoreAnimSet callers: CanFire, IsReloading, PostCheckDIDown,
  OnWeaponHit, the new 0x2a5800, 0x2abe70, 0x2afad0; BuddyPickupRefpoint now unused. Done with zSeal (2026-12-10): seal_env.cpp (AlignForPickup, HomingStep, AbortWeaponChange, WeaponHitAnim, the callers).
- seal_control.cpp: CSealCtrl::PreTick calls CanProneAimNow (0x291910, 0x291a68);
  SampleActionAvailable calls IsJumping / IsLanding; the ctor's +0x172 bits, among them the
  clear of bit 17 (m_ai_no_wallstop) at 0x294068 .. 0x294074 (release), mask -3. Done with zSeal (2026-12-10): seal_control.cpp:PreTick / SampleActionAvailable / CSealCtrl().
- data: 0x48ca88 is its own new 4-byte object (CheckRestoreAnimSet), today counted inside @2544's
  map row; the new objects 0x469920 / 0x469930 / 0x469940 (12-byte reference points), 0x4699f0
  "rifle", 0x48ca8c / 0x48ca90.
- seal_ai.cpp: InitAiBrain sets, GetDefaultRouteType clears m_ai_no_wallstop; CanPushAiState's
  second argument (RestrainBuddy passes 0). Done with zSeal (2026-12-10): seal_ai.cpp:InitAiBrain / GetDefaultRouteType; seal_aistate.cpp:CanPushAiState.

## Behaviour risks for stage 5

- Landings now push the get-up from PopBlend (flag 0x2); falls, landings and jumps cut to the
  base; stunned seals can act unless falling. Remote seals skip CanCrouch / prone tests and land
  without popping.
- Crouched movement uses new sets and weights per quadrant; the fast crouch threshold is higher.
- Knife and restraint first align (sneak, homing) and act from the callback at fraction 3; only
  AI victims can be restrained. A blast's push is the in-air velocity alone, capped at 100.
- AIs stop at walls unless m_ai_no_wallstop (set by InitAiBrain); the bit is not cleared by the
  CSealCtrl ctor yet (seal_control's part).
- Resolved with part D (2026-12-05): HomingStep and Tick_0's end-of-homing block exist, so the
  callbacks AlignToStabBuddy, AlignToRestrainBuddy and a crouched CrouchToPickupBuddy set at
  fraction 3.0 fire when the homing ends (the second agent re-read the block in the release).

## Corrected on the way, not release changes

- The ten throw tables (stand_throw .. running_pistol_throw) and CROUCH_TOSS_FRAC: __sinit fills
  them in both executables (0x46c6c0 ..); the port had them zero. GetPutativeFirePointW's AI
  throw start moves off the node's origin.
- ClearStack returns its last top (both executables keep v0).

## Doubts for the coordinator

- Settled (k37): +0xe70 is `m_crouch_thr_x` (the strafe throttle), +0xe74 `m_crouch_thr_z` (the
  forward one); names swapped in zseal.h and seal_body.cpp, the compiled unit unchanged.
- RestrainBuddyCallback's class: the approved list says CZSealBody; written free, as
  PickupBuddyCallback (a tail jump with a0 / a1).
- FlingBody stores 50 x falloff only when the scaled dir.y is smaller (max) (0x27f9e8 ..
  0x27f9f0 (release); corrected after k37).

## Checks

- `srcmarks.py --check gamez/zSeal`: 1403 findings before, 1259 after; none for seal_body.cpp,
  seal_weapon.cpp or their data rows. After k37's corrections and the data map's regeneration:
  1201, still none for part B; `units zSeal` 28 of 28, link exit 0.
- Port: `units zSeal` 28 of 28 (before the seal_env worker's edits); the whole sweep 235 of 243:
  the 8 failures (Apps/FTS units) are zseal.h:1289 `IsOnLadder(CLadderData *)` without a
  declaration of CLadderData, and the link stops in seal_env.cpp (WeaponHitAnim calls an
  undeclared AbortWeaponChange): both the seal_env worker's edits in progress; seal_body.cpp,
  seal_weapon.cpp, seal.cpp, fts_mission.cpp, fts_remote.cpp compile.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit source-baseline --strict`: pass.
