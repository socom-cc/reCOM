# Stage 4: gamez/zSeal, part H2 (ai_target, seal_aifollow, seal_ailines; CAiTarget)

Part H2 of gamez/zSeal: the rows of `src/gamez/zSeal/ai_target.cpp` (9 deviating, 1 new, 4
exact), `seal_aifollow.cpp` (15 deviating, 3 new, 2 exact) and `seal_ailines.cpp` (5 deviating,
12 removed, 5 exact), their data rows, and in `zseal.h` the release layout of `CAiTarget`. The
other parts' notes are `stage4-zSeal.md`, `-b` .. `-g`. Worker `socom-release-stage4-w48`,
2026-12-10.

Second agent: `socom-release-stage4-check-k47`, 2026-12-10: three behaviour faults (HandleFollowTickStance tested the wrong team bit and lacked two of the release's changes; FollowTick's give-up test applied to every follower where the release applies it to a handle-0 follower beyond the wait-up distance; the debug line colour started at 0 where the release starts it at (1, 0, 0)) and one folded float word, corrected by a small worker (w52) and rechecked by `socom-release-stage4-check-k49`, which also read in full the ten functions the first check had scripted; CAiTarget's layout (96 bytes) against the port compiler's, every one of the about 45 IsTargetValid call sites against the release's own calls, all changed functions of the three files read in full; one owner and two data pairs settled: matches the release.

Method: part F's helpers (`L.py`, `d.py`) copied to `build/release/stage4-w48`; every pair of the
three files diffed with the offsets folded, the release read in full where the diff was not an
offset shift; the CAiTarget members from its constructor and every access through CSealCtrlAi
(+0x574 = 1396, +0x5d0 .. +0x5d4) and CTurret (+0x170) in the release's disassembly. Ghidra not
needed.

## Layout: CAiTarget (100 bytes, 96 in the release)

From the constructor 0x300a30 (release) and every access. CTarget (40 bytes, zEntity) unchanged.

| prototype | release | member | evidence |
|---|---|---|---|
| +0x0 .. +0x5b | the same | `m_target` .. `m_last_vel` | the ctor's stores, every pair |
| +0x5c bit 0 | +0x5e bit 0 | `m_reset_aim` | ModifyAimDir 0x2ffec0 (tests, sets 1); SetTarget / Tick / OnSetVisible set it |
| +0x5c bit 1 `m_first_aim` | - | removed | replaced by the two counts below |
| +0x5c bit 2 | +0x5e bit 1 | `m_targeted` | SetTarget 0x3003e4, UpdateTarget 0x3008b4 copy CTarget's bit 4 both ways; CSealCtrlAi::CanEngageTarget sets it (0x26bdb8) |
| `m_unused : 30` (+0x5c, into a second word +0x60) | +0x5e bits 2-15 `u16 m_unused : 14` | `m_unused` | the ctor's `lhu` / `sh` at +0x5e, mask 0xffff0003 (0x300b14) |
| - | +0x5c | `u8 m_misses_left` (new, guess) | ModifyAimDir counts it down while it draws the error from 0.85 x max (0x2ffed0 .. 0x2ffef8); SetTarget (new entity), OnSetVisible (in sight), Tick (a drop that changed the entity) and the ctor reload it from +0x5d |
| - | +0x5d | `u8 m_miss_count` (new, guess) | ctor 4 (0x300afc); SelectFireParams 4 / sniper 2 / navy seal 0 (0x26bf64, 0x26c090, 0x26c09c); InitAiBrain 0 (0x274cc0); CTurret::AcquireTarget 0 (0x39724c) |
| +0x60 (second bit word) | - | gone | the ctor writes nothing past +0x5f; CTurret's m_aiParams 4 lower (zVehicle) |

**CSealCtrlAi (a checked layout; a forced addition, not a fault of its offsets):** the 4 bytes
CAiTarget gave up hold a new `f32 m_no_target_range` at +0x5d4 (guess: the name): the ctor stores
1.0 there (0x2759c8), SensorPreTick stores the nearest hostile CTarget::GetRange there (0x2c3210,
`swc1 $f0,1492(s4)`), SetTarget's navy-seal hint takes it as the range when there is no target
(0x26c6d0). Every later member keeps its +0xb8 shift. `ai::color_stack` (seal_ailines.cpp, below)
is retyped.

GCC: the two bytes and the `u16` bit fields give +0x5c / +0x5d / +0x5e as in the release
(CTarget's members before them follow the port's sizes).

## Deviating (ai_target.cpp)

| release | prototype | function | change |
|---|---|---|---|
| 0x300a30 | 0x2ea2d0 | ctor | the two counts (4, 4), m_targeted's new bit, no +0x60 word |
| 0x2ffe90 | 0x2e9900 | ModifyAimDir | while m_misses_left > 0 the error is drawn from 0.85 x max (0x3f59999a, written `0.850000024f`) and the count goes down; was: the first shot only (m_first_aim) from 0.75 |
| 0x2fff60 | 0x2e99e0 | OnSetVisible | IsTargetValid (inline) for the alive flag; in sight: m_misses_left = m_miss_count (was m_first_aim = 0) |
| 0x3000e0 | 0x2e9ad0 | Tick | IsTargetValid (inline); a changed drop reloads the miss shots |
| 0x300260 | 0x2e9b90 | GetTimeVisible | calls IsTargetValid |
| 0x300360 | 0x2e9ca0 | SetTarget | a new entity reloads the miss shots (was m_first_aim = changed) |
| 0x3006c0 | 0x2ea020 | UpdateTarget | source unchanged (bit moved, the CTarget copy inline) |
| 0x300320 | 0x2e9c40 | UpdateLastKnownPosW | source unchanged (GetPosW inline) |
| 0x2ffca0 | 0x2e96d0 | ai::CheckLineOfFire | source unchanged (GetPosW inline) |

New: 0x300940 `CAiTarget::IsTargetValid() const` (name: the user's decision, row 77): no entity or
a dead one: false; not a seal: true; a seal whose controller IsAi (virtual +0x30) and whose
GetSealCtrlAi (+0x38) is set: false when it snoozes (+0x281 bit 1) or sleeps (bit 0). 78 call
sites in the release.

Static initialiser 0x485360 `__sinit_seal_unknown.cpp` (approved row 625): confirmed
ai_target.cpp's (CSTable(0, 0x400) at 0x522180, destructor record 0x522170, before offset$1498
0x5221a0 in .bss; its code follows seal_airesponse's sinit 0x485320 as ai_target's code follows
seal_airesponse's). Written: `static unsigned char MultiplayerMsgStrings[28]` with a `release
0x522180: new` mark (zSeal's style for that object); the two data rows have no owner in the map
(`-`): their owner should be ai_target.cpp.

Strings / data compared: @1484 (0x48e300, 8 bytes 0), height$1495 18.0, offset$1498: exact pairs,
the same words.

## Deviating (seal_aifollow.cpp)

| release | prototype | function | change |
|---|---|---|---|
| 0x2f5760 | 0x2e10d0 | HandleFollowTickPointMode | the look is AI_LOOK 3 (prototype's AIL_TASK 5) |
| 0x2f5840 | 0x2e11b0 | HandleFollowTickMasterPath | a short trail holds only the player's followers (`m_master != ftsGetPlayer()`), others go on |
| 0x2f5940 | 0x2e12a0 | HandleFollowTickStance | a seal of team bit 0x40000000 only SetStance(0) and returns (0x2f5944 .. 0x2f5988); after a failed GetDuckStance the master's stance (`theirs`) 0 leaves the stance (0x2f5aa4 .. 0x2f5aac; no such guard in the prototype); a seal of team bit 0x20000 gets stance 0, still through SetStanceDelayed with the 0.5..1.5 s delay (0x2f5b14 .. 0x2f5b2c); the distance by CAiMaps::GetLocationDelta |
| 0x2f67a0 | 0x2e1d80 | CAiSFollow::Tick | no longer ends itself (no follow-chain head lookup, no m_setup clear) |
| 0x2f68b0 | 0x2e1f20 | CAiSFollow::OnSignal | 0: ClearRoute first; 1: a prone follower to crouch (SetStance 1); 2: collision on (was off); 3: off (was on); 4: an empty case |
| 0x2f6aa0 | 0x2e20e0 | GetSnakeFollowLoc | a new sixth argument `soil_only` (cells across only on soil 2 / 4 / 12 / 5); the step across (-dir.z, dir.x), reversed for a negative side |
| 0x2f6800, 0x2f63a0, 0x2f6350, 0x2f6270, 0x2f6260, 0x2f61f0, 0x2f5f00, 0x2f5ba0 | | GetStatus, SetFollowMaster, SetFollowOffset (sqrt.s), GetFollowMaster, HasFollower, InvalidateFollowParams, UpdateFollowParams (cvt.w.s), HideCheck (GetPosW inline) | source unchanged: the layouts' offsets |

`__vt__10CAiSFollow` 0x48a070 marked (13 slots, no new override).

## seal_ailines.cpp

`ai::color_stack` (the prototype's MSL list of CPnt3D) is two PNT3D in the release: the current
colour and the saved one (0x522050 / 0x52205c (release)); the sinit sets the saved to (1, 0, 0),
copies it into the current one (0x4851f0 .. 0x485230): both start at (1, 0, 0); it registers no
destructor. PushLineColor 0x2f8410 saves and replaces, PopLineColor 0x2f83d0
restores; DrawLine 0x2f8030 / LineTo 0x2f81a0 read the current one (source unchanged). The 12
removed rows are the list's template helpers and `~color_stack`: none had a fence or a source
definition (srcmarks lists them as notes); the class has no destructor any more. Removed data
@2581 "Memory allocation failure" and @2490 named in PushLineColor's mark, @1993 (the list's
destructor record) in ai_line_color's.

## Stand-ins made real (IsTargetValid, the miss count, the +0x5d4 range)

- seal_ai.cpp: TargetLost's use in AttackTick (two tests), IdleTick 0x26d440, SelectFireParams
  (and the two m_miss_count stores), CanEngageTarget, SetStanceTimer, DoSetStance 0x269a00,
  AcquireAiAware 0x268400 (three), UpdateThrowFireParams 0x266250, pursue_seen and
  CAiSPursue::Tick, OnSeeCorpse; SetTarget's range (`m_no_target_range`); the ctor's
  `m_no_target_range = 1.0f` (an unmarked line in the unworked last third). Done with zSeal (2026-12-10): seal_ai.cpp:CSealCtrlAi() (part F3b).
- seal_unit.cpp: 0x2e9260's called target, IsTargetSeenByOther.
- seal_airesponse.cpp: CAiSReload::Tick, CAiSEvent (0x2fc39c), CAiSFlee case 5, CAiSRush (two).
- seal_aistate.cpp: CAiSBreach's end test. seal_aievent.cpp: ev_target_stale, ev_target_seen,
  the ally's test in HandleEvent.
- seal_tasks.cpp: CTTarget (0x2cf680), CTDeploy (0x2ce684), CTState RUSH (0x2c7040).
- The marks there reworded (no "waits").

## Touched outside the module

- zVehicle veh_turret.cpp (checked): CTurret::Tick, the aim test, AcquireTarget (two tests and the
  `m_miss_count = 0` at its end, 0x39724c), SetTarget: IsTargetValid; the marks / comments that
  waited reworded.

## Other notes this finishes

stage4-zSeal-e.md:101, 113, 141; stage4-zSeal-f1.md:113, 206, 210, 218; stage4-zSeal-f2.md:27-29,
118, 210-211, 286-287, 319; stage4-zSeal-g.md:147-150, 225, 307, 316; stage4-zSeal.md:97, 252,
370, 371; stage4-zVehicle.md:22, 58, 59, 98, 109-111, 125.

## Reads of other parts' classes

None left as offsets: CSealCtrlAi's m_snoozing / m_sleeping (+0x281 bits 1 / 0) and m_navyseal,
CEntity's m_aware_counter (+0xd8) and m_team are in written layouts.

## AI_LOOK uses seen

HandleFollowTickPointMode: release 3 (AIL_TASK 5), written `(AI_LOOK)3`. FollowTick's two
SetLookDirW (0x2f535c, 0x2f5694) not read yet.

## Map rows believed mispaired

- ai_line_color: settled by the coordinator as 0x509a30 <-> 0x522050 (24 bytes); the new rows
  0x522060 / 0x522064 are words of its saved colour. @1966 settled as 0x475348 <-> 0x48cea8 (4
  bytes); 0x48ceac is a new object of seal_aifollow.cpp. The sinit 0x485360 is ai_target.cpp's
  (marked `release 0x485360: new` there).
- 0x522170 / 0x522180 (owner `-`): ai_target.cpp's.

## Part H2: FollowTick and its helpers (worker socom-release-stage4-w50)

| release | prototype | function | change |
|---|---|---|---|
| 0x2f3590 | 0x2df1c0 | FollowTick | in STATE_FOLLOW a missing or dead master: HOLDPOS and return (no distance test; lostFollowThreshold / init$2299 removed); a too-short trail creeps (move 0); a handle-0 follower beyond the wait-up distance (after the waitUpTimer update) and farther than 600 from the goal: nothing this tick (static 0x48e224, guard 0x48e228; 0x2f418c .. 0x2f41bc, reached only from 0x2f417c / 0x2f4188; handle != 0 or within the wait-up distance skip it); INIT: the front seal or handle 1 clears the unit's hold-up; case 9 pushes nothing (no STATE_AVOID); following: a team-0x40000000 seal matches its master's speed (0x48e264 3.2 slops, 0x48e26c 1.0, 0x48e274 0, clamp 1.0 at 0x48ceb4); HIDE: no SetRoute, no look timer, ChooseLookDir count 10, AI_LOOK 0; at the end: waiting creeps with move = goal position valid and CheckFollowFireLane(4); following needs CheckFollowFireLane(3), else looks (AI_LOOK 0, 30 degree scan) and creeps 0 or stops; otherwise creeps 0 (was AllStop); no Debug line (@3397, @3496 removed) |

CreepTick's move: 0 (0x2f387c), computed (0x2f5610), 0 (0x2f56e0), 0 (0x2f5714). No PushAiState
or CanPushAiState call is left in FollowTick.

New: 0x2f63c0 `CSealCtrlAi::CheckFollowFireLane(u8 mode)` (name: the user's decision, row 117),
0x2f6fc0 `InFireCone` (guess, sheet 2 row 361, file-static), 0x2f7290 `PointInWedgeXZ` (name:
the user's decision, row 118, file-static); their statics 0x48e190 .. 0x48e1bc and the answers
0x48ceac (1, after @1966 0x48cea8) / 0x48ceb0 (3). See the marks for what each computes.
CheckFollowFireLane's tangent: the release computes `tanf(0x3f32b8c2)` at run time (0x2f64b0),
giving 0x3f56cf3b; GCC would fold `tanf(0.698131741f)` to 0x3f56cf3c, so the source holds the
run-time word as one constant `0.839099587f /* 0x3f56cf3b */` (read back from the compiled unit:
0x3f56cf3b).

AI_LOOK: FollowTick's two SetLookDirW pass release 0 (0x2f535c, 0x2f5694), written `(AI_LOOK)0`.

## Behaviour risks for stage 5

- A follower whose way crosses the player's fire cone (the player's weapon up, within 125 / 50)
  stops and watches instead of walking; the first follower (handle 0) beyond the wait-up distance
  and more than 600 from its goal stands still.
- A follower of team bit 0x40000000 always stands at once; one of team bit 0x20000 stands after
  the usual delay; with the master standing (stance 0) a follower that cannot duck keeps its
  stance.
- AIs aim off on purpose for their first 4 shots after acquiring or re-seeing a target (2 with a
  sniper rifle, none for navy seals and turrets), from 0.85 of the error.
- IsTargetValid drops a sleeping or snoozing AI seal as a target everywhere.
- A follower state no longer ends when its master dies (CAiSFollow::Tick).
