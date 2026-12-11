# Stage 4: gamez/zSeal, part F2 (seal_ai.cpp, release 0x2676e0 .. 0x270af0)

Part F2 of gamez/zSeal: the second third of `src/gamez/zSeal/seal_ai.cpp` by release address
(41 deviating, 11 new, 13 exact rows), the removed 0x260e70 / 0x264170 / 0x2641a0 / 0x2641d0 /
0x264250 and their data rows. Workers `socom-release-stage4-w43` (about two thirds of the rows)
and `socom-release-stage4-w45` (the rest: from SelectFireParams 0x26bea0 to SetSleeping 0x270af0,
the removed debug output, aiDeployList), 2026-12-10. Every row of the range is written; Output
and Debug stay defined while part G's files still call them (below).

Second agent: `socom-release-stage4-check-k42`, 2026-12-10: three behaviour faults (FireWhenReady kept the prototype's 0.98 where the release's head-to-look threshold is 0.92; CSealCtrl::CreepTick's tolerance is 0.05, was 0.1; FindEnemyNear went on past the first candidate, which decides in the release) and a sum the release makes at run time, corrected by a small worker (w47) and rechecked by `socom-release-stage4-check-k43` from its own compile; the attack tick, path following, the ladder climb with its flag bits, the look-ahead, weapon choice, the fire parameters, the creep ticks and the finders read in full; m_last_mode and CAiWepHint's bits against the port compiler's layout; three data rows settled: matches the release.

Second reading: `socom-release-stage4-check-k55`, 2026-12-11 (the 12 functions the first checker covered by script only, each read in full beside the release): no fault: matches the release.

Method: F1's helpers copied to `build/release/stage4-w43` (`dr.py` folded diffs, `ls.py`,
`mydata.py` for the data findings of the range, `elf.py` for bytes); every changed function read
whole in the release beside the prototype; compares against registers traced to their loads.
Floats written nine-digit, rounded up, and read back from `seal_ai.s`: 0x3f733333 (aware_scale),
0x3ecccccd, 0x3f666666 (duckThreshold), 0x3f19999a, 0x3f79999a (0.975), 0x3f7c1bda
(fineTuneThreshold), 0x3f5db3d0 (min_dot), 100 / 75 / 8 exact.

## Layouts

| type | change | evidence |
|---|---|---|
| CAiWepHint (zseal.h) | the bit fields one u32 word (were u8; bits 0-13 the same); new `m_unused : 18` (bits 14-31, was m_unused : 2 and padding), only cleared | AttackTick 0x26b068 .. 0x26b0e0, CTFireMode::Parse 0x2cec64 (`and 0x3fff`) |
| CAiSAction (zai.h) | two new overrides: CanScan +0x24, CanPushAiState +0x18 | __vt__10CAiSAction 0x489bf0 |
| CSealCtrlAi (zseal.h) | no Dump override any more (vtable +0x68 = CSealCtrl::Dump 0x2735b0); new methods PostSoundEvent, SetStanceTimer, CanEngageTarget; SetRouteType removed | vtable 0x489c30; the rows |

No change to the layouts of CSealCtrlAi, CZSealBody, CZKit, CSealCtrl, CSealUnit. CAiTarget's
release flag word differs (CanEngageTarget sets byte +0x5e bit 1, the ctor 0x300a30 writes bytes
+0x5c / +0x5d and bits of +0x5e): ai_target.cpp's layout; the source uses the member names.

## Functions done

Deviating:
- PlayAiSound 0x268000: a dead seal plays only 59 / 60 (CHRSND_DEATH, _DEATH_QUIET); with the
  new bool a non-SEAL's line posts a voice event (250, 0.5 s).
- ConfirmAiState 0x268120: no leader, no answer; look 7 (AIL_BUDDY 8 in the prototype); Debug gone.
- AcquireAiAware 0x268400: a sleeping deep sleeper takes nothing; the level must rise above our
  own; only within 1.0 x the buddy's m_awareTimer (new static 0x48db74); SetAiAware(aware, 1); at
  level 4 the target is marked known; the buddy gives a hand signal by level (new table
  0x44b1c0 .. 0x44b1c8: range^2, signal, chance; levels 2-4: 2500 / 6 / 0.25, 22500 / 5 / 0.5,
  22500 / 4 / 0.4).
- SetAiAware 0x268820 / 0x268990: a sleeping deep sleeper ignores them; a dead seal's level /
  value is 0; the first raises through the second.
- DoReaction 0x268a90: FLEE no longer clears the states; pushes not critical.
- ActivateEx 0x268dd0: the script state pushed critical; Debug gone.
- AnimSignal 0x268ef0: signals 1, 2, 3 and 6 go to every stacked state's OnNotify(anim, signal)
  bottom up, the top state last (CAiSScript::OnNotify 0x2ed130 does what cases 1-3 did; seal_aistate.cpp's, not
  written); signal 4 pushes SUSPENDED critical with options 0x80000007.
- SetRoute(loc) 0x269260: a stealth route over 200 cells (|dx| + |dy|) gets bias 0; Debug gone.
  SetRoute(list) 0x269140, ClearRoute 0x2697d0: Debug gone.
- GetDefaultRouteBias 0x269630: aware_scale 0.25; a goto state reads its state again (unused).
- GetDefaultRouteType 0x2696e0: a team-mate sneaks in a goto state with option bit 0 or 7 (no
  awareness test); an offline restrained enemy gets PATH_RESTRAINED and clears m_ai_no_wallstop.
- DoSetStance 0x269a00: prone denied on a cramped cell (action, inside, soil 6 / 7 / 11) instead
  of m_inside; stance goal -1; the desired state written once.
- SetStanceDelayed 0x269d20: the random delay through the function again; Debug gone.
- GetDuckStance 0x269fd0: range 100 in a follow state, else 75 (new statics 0x48db44 /
  0x48db4c; duckRange 0x475e84 removed).
- ChooseWeapon 0x26a1a0: item 152 never chosen; score 1 without the accuracy rule, best from -1
  with it; a change selects the fire params.
- FireWhenReady 0x26a770: line-of-fire range 8 (new static 0x48db3c; was 10); the head-to-look
  threshold 0.92 (static 0x48db34 set to 0x3f6b851f at 0x26a7d0 .. 0x26a7dc; was 0.98; the
  GetAimDot test's 0.98 at 0x26a93c unchanged).
- AttackTick 0x26a990: TargetLost (visible or seen within 3 s) keeps the attack; the 0.6
  accuracy a static (0x48db1c); reload / no-ammo pushes not critical, a SEAL out of ammunition is
  refilled with 30 rounds; CanPursue asked after cover / sniper / guard (cannot pursue: target);
  a pursuit under hold fire gets options 0x80000004; the visible-time test is CanEngageTarget;
  flag 0x1000000 flattens the look direction; a fired worked throw plays sound 11; each shot
  scales the discipline by 0.975 (0x48c9fc); the trigger sum in float (ResetTrigger, shared with
  SelectFireParams and StopAttack).
- ComputeTurnThrottle 0x270380: fineTuneThreshold 0.9848 (was 0.866).
- Source unchanged (offsets): SetDoReaction 0x268d10, SetHoldFire 0x269080, GetValve 0x269100,
  SetRouteSearchLimit 0x269130, GetRouteFailed 0x269830, GetRouteComplete 0x2698a0,
  SetupAnimations 0x269920, SetSprayTimer 0x26bde0, SetValve 0x26c580, SetThrottle 0x26d620.

New (names: approved-names.tsv, no guess): CAiSAction::CanPushAiState 0x2676f0 (row 108),
CanScan 0x2676e0 (row 107), PostSoundEvent 0x267f60 (row 109; its second argument is not read:
0.5), SetStanceTimer 0x269ed0 (row 110: the body's m_desiredPeek and m_peek_timer), 
CanEngageTarget 0x26bc70 (row 111).

Removed: SetRouteType 0x260e70 (its one caller CAiSGoto::Tick dropped the call).

Exact pairs: FindCoverLoc, FindPeekDir, OnActionButton and the three Perform*, both GetAiAware,
SetStance, CanAttack, Rfloat::operator=, SlideTick (CSealCtrlAi), AllStop, the two CAiPath
vector helpers: not edited.

String / table compares: @8740 (AnimSignal, 7 cases, rewritten), @5234 (F1's, below); the
hand-signal table bytes read from 0x44b1c0. The other functions of the range not yet compared.

## The second worker's rows (w45)

Method: w43's helpers copied to `build/release/stage4-w45` (`dr.py`, `ls.py`, `mydata.py`, `elf.py`,
`cc.sh`, `full.sh`) and k41's `flt3.py` (compiled float words against the release, range
arguments added). Every row read whole in the release; jump table 0x469380 (release) read by
bytes; register compares traced to their loads; the floats read back from `seal_ai.s` (0x3eb33333,
0x3f933333, 0x3f666666, 0x3f5db22d, 0x3dcccccd, 0x3e19999a; no word one ULP low).

### Layouts (w45)

| type | prototype | release | member | evidence |
|---|---|---|---|---|
| CSealCtrlAi | padding after m_mode | +0x3b9 | `s8 m_last_mode` (new; the mode before the last change) | SetAiMode 0x270ac4, LadderClimbTick 0x26f79c / 0x26f7b0, 0x2f9f30 (release) |
| CSealCtrlAi | +0x3f0 (F1) | same | `m_ladder_flags`: bits named (`AI_LADDER_FLAGS`, zseal.h): 1 wait, 2 approach, 4 move to, 8 up, 0x10 down, 0x20 step off, 0x80000 saved m_do_aimap_collide, 0x100000 pass the path point | LadderClimbTick, PathFollowTick 0x26d9b4 .. 0x26da04, SetAiMode 0x2708c8 .. 0x270ab8 |
| AI_MODE (zai.h) | AIM_MAX 7 | 7 | `AIM_LADDER` (new enumerator; AIM_MAX now 8, unused) | PathFollowTick 0x26da00, PreTick's table (8 cases), CreepTick 0x26d094 / 0x26d338 |
| PATH_LOOKAHEAD (seal_ai.cpp) | 16 bytes | 0x2c bytes | +2 m_occupied, +3 m_drop, +4 m_check_height, +0x8 m_where, +0xc m_range, +0x10 m_dot, +0x14 m_target, +0x18 m_facing, +0x24 m_height, +0x28 m_testing | the callers' set-up, LookAhead, _look_ahead |

The m_last_mode byte is new against F1's CSealCtrlAi layout (it sits in the prototype's padding:
no offset moves). F1's "0x80" ladder mask was the byte mask of m_do_aimap_collide (+0x171 bit 7);
the m_ladder_flags comment is corrected (0x8 is up, 0x10 down).

### Deviating (w45)

- SelectFireParams 0x26bea0: nothing without a valid target (thrown items included); by
  GetIDType: a pistol always single shots (0.15 + 0.35 down, 0.15 + 1.15 up); without bursts a
  sniper rifle 0.15 + 0.35 / 1 + 2, every other item (grenades, launchers, single-fire rifles)
  0.1 / 8; BURST-only weapons always burst; the AUTOFIRE coin `0 + 1 x random <= 0.5`; the fire
  mode set for every item. New statics 0x48db04 = 4 / 0x48db0c = 2 (guards 0x48db08 / 0x48db10)
  feed CAiTarget +0x5d (a miss count: navy seal 0, else 4, a sniper rifle 2): not written (below). Done with zSeal (2026-12-10): seal_ai.cpp:SelectFireParams (m_miss_count).
- SetTarget 0x26c600: after the change a navy seal calls ChooseWeapon (hint: quiet = hold fire,
  quiet again 2, auto 1, burst 1, accuracy at the target's range; no target: CAiTarget +0x60,
  0 stands in); another AI, once per game (new static 0x48d9e8), makes a targeted team-2 seal's
  unit answer (CSealUnit::PlayUnitResponse(19)). Done with zSeal (2026-12-10): seal_ai.cpp:SetTarget (m_nearest_enemy_range).
- SlideTick 0x26c8e0: source unchanged (GetPosW inline, sqrt.s).
- CreepTick 0x26cd00 (CSealCtrl): a new bool `move`: the goal position only with it; in AI mode 7
  the AI turns while moving; the goal direction is reached within 0.05 (@3546 0x48ca3c
  (release) 0x3d4ccccd, read at 0x26d0ec; was 0.1).
- CreepTick 0x26d1a0 (CSealCtrlAi): with move and a goal position LookAhead(7.5) to the goal's
  cell; not clear: the goal position dropped and move false, except in mode 7 without a seal in
  the way.
- IdleTick 0x26d440: the timer held at 0 while the target is valid or the top state is
  STATE_ACTION; CreepTick(dT, true); Output gone (@10537).
- PathFollowTick 0x26d680: see "PathFollowTick and LadderClimbTick" below.
- _look_ahead 0x26f210: the start cell stores dot(facing, m_dir) and its height; an occupied cell
  is a seal in the way; walkable = soil not 0 / 8 / 9 / 10, and in a turn (dot < 0.9) no action
  and not soil 6; with m_check_height the walk continues and marks a drop (soil 6 or a rise over
  2 per unit, static 0x48daa4 / guard 0x48daa8).
- LadderClimbTick 0x26f5f0: see below; void now.
- SetAiMode 0x270680: top state FOLLOW forces follow mode, a climb anim (46-48) ladder mode;
  ladder mode not left while climbing; leaving it restores m_do_aimap_collide from 0x80000 and
  with 0x100000 into path mode passes the point; entering it saves the flag; m_ladder_flags no
  longer reset; m_last_mode kept; Debug, names (@3215), aiLogEnabled and the tables @11433 /
  @11438 / @11439 gone.
- SetSleeping 0x270af0: every change resets m_stuck (inline Reset); the waking Debug and its
  awareness test gone (@11482).

### PathFollowTick and LadderClimbTick

PathFollowTick no longer calls LadderClimbTick. Its action switch (table 0x469380 (release), 6
cases, was @11016) gains case 4: a ladder whose next point is in reach (delta < 2) and holds
another action sets m_ladder_flags = 1 | (8 up when the next cell's altitude is above the seal,
else 0x10) | 0x80000 when m_do_aimap_collide, m_ladder_action, stops, SetAiMode(7) and passes the
point. Doors: the push takes flags 3 when an action state of another action is on top at a
substate < 5; options 0x80000002 (was 16) for opening and shutting. Waypoint and cross-map speed
0.35 (were 0.2 / 0.25). The look-ahead is LookAhead(30) with the record above; a restrained seal
led to a drop pushes STATE_PATHRECO (options | 0x80000001); the stuck timer (stuckThreshold$3433)
is replaced by m_stuck.UpdateCell (blocked) / UpdateSeal (seal in the way, FindSealAtLoc). Within
10 units of a point more than 30 degrees off the facing the AI only turns (statics 0x48dac4 =
0.866, 0x48dacc = 10). The prototype's stopping-distance terms are still computed and dropped
before the speed choice (kept). The Output strings @11011 / @11012 are gone.

LadderClimbTick is AI mode 7's tick (PreTick): speed 0.5; flag 1 waits until nobody is on the
ladder (CLadderData::m_users <= 0) or CZSealBody::IsOnLadder, given up after 15 s (mode before,
the ladder words cleared, goal 3 cleared, speed 1); flag 2 sets a goal 15 units from the ladder's
middle along the action direction turned by 4 (static reverse_ladder_dir) at the height of its nearer end,
tolerance 1, facing that direction (no ladder: the plan aborted and the path cleared); flag 4
creeps there until a climb anim runs (none and no goal: given up with the path cleared), then
clears the goal and stops; flag 8 / 0x10 climbs at throttle +-0.75 (static 0x48da84), then sets a
goal 10 units ahead (up, timer 1.5 s) or behind (down) of the node (static 0x48da8c, tolerance
3) and flag 0x20; flag 0x20 creeps off, then 0x100000, the mode before, the words cleared, speed 1;
no flag while climbing: 0x10. Statics 0x48da84 .. 0x48daa0 new; mmt_move$3307, _look$3310, their
guards and @11225 gone; CAiPath::next's guard 0x475600 unused (mispaired with 0x48d200, main.cpp's
__nInit object: stage4-Apps-FTS.md:141).

### New (w45)

0x26c890 `SetTargetEntity` (guess; sheet 2 row 342 proposes the overload SetTarget(CEntity *),
which would make every `SetTarget(NULL)` of the source ambiguous: callers CAiSGoto::Tick,
CAiSRush::Tick, part G); 0x26eb20 `FindSealAtLoc`, 0x26ecb0 `FindSealInRange` (free functions),
0x26ee30 `CSealCtrlAi::FindEnemyNear` (guesses, sheet 2 rows 343-345; the three share an inline
"awake live seal" filter: type 2, alive, not a sleeping or snoozing AI; FindSealInRange returns
NULL at the first matching seal out of range; FindEnemyNear tests CanAttack(m_entity) inline and
the first candidate decides too: within the radius it is returned, else NULL (0x26efc4));
0x26f020 `LookAhead` (row 112, no guess; `bool (float dist, const CAiMapLoc *, PATH_LOOKAHEAD *)`:
the top state STATE_FOLLOW offline sets m_check_height from CZSealBody::m_restrained;
WalkLine; a seal in the way counts only when another seal stands there; true when clear);
0x2704c0 `UpdateThrottle` (row 113; a static 0.65 0x48da5c set, never read). CAiSAction::Tick's
waiting call made real: LookAhead(2.0, m_loc) at 0x2670a8 (its re-route on a seal in the way is
dead in the ELF too: LookAhead answers true only without one).

### Removed (w45)

SetDebug 0x264250 (no caller) and PutAiLog 0x2641d0 (body already gone): removed marks. Output
0x264170 and Debug 0x2641a0: removed marks, definitions and declarations KEPT while part G's files
call them (the release has no such function, so every call is gone there): seal_aievent.cpp 107,
303, 328, 634, 647; seal_airesponse.cpp 208, 1445, 1452, 1889, 1900, 1908; seal_aistate.cpp 2066,
2076, 2286, 2334, 2345 (lines at 09:30; part G edits them now). Calls removed here (no marks):
seal_ai.cpp InitAiBrain's ClearRoute Debug (about 1344), OnWeaponHit (1591), OnStateChange (two),
Tick (aware change), PreTick (AIM_HOLD "spinner"); seal_sensors.cpp CQB range / CanUseCQB failed
(about 750, 768), lost sight (1114), EnemyCallout (1351); seal_aifollow.cpp the follow-mode Debug
and its names table (1040).

### Data (w45)

aiDeployList 0x468fd0: {121, 122, 123, 126, 171, 173, 175, 152, 0xff} (11 bytes, read from the
release). The data findings of the rows are named in their marks. AI_LOOK: IdleTick passes 0 in
both (AIL_NORMAL); no new cast.

### Reads of other parts' classes (re-verify when their layouts land)

- CAiTarget (ai_target.cpp): +0x5d byte (miss count; SelectFireParams, waits), +0x60 float
  (SetTarget, 0 stands in); IsTargetValid in SelectFireParams, IdleTick (alive flag). Done with zSeal (2026-12-10): ai_target.cpp:CAiTarget::IsTargetValid; seal_ai.cpp (m_miss_count, m_nearest_enemy_range).
- CAiSPathRecover (seal_airesponse.cpp): m_dest written at +0xc0 (release) by PathFollowTick.

## F1's checker items (k41), done here

1. Dump: the override's declaration dropped in zseal.h (release: removed comment), its
   definition removed in seal_ai.cpp under its fence (last third's range: the declaration cannot
   go alone); the port's vtable word is `_ZN9CSealCtrl4DumpEv` (seal_ai.s). The vtable row is an
   exact pair in the regenerated map: no mark (zseal.h comment only).
2. @5234 0x4690f0 named in 0x260df0's mark (7 cases, same order as 0x451210).
3. m_do_lookaround's comment in zseal.h and F1's note corrected (InitAiBrain sets, CAiSBreach
   OnSignal clears / sets).
4. CanScan / CanPushAiState: written (above).
5. zai.h CAiSAnimate comment: +0x3c.
6. CAiSGrenade::Tick: the static read through a volatile access, so the sum is made at run time
   (no 0x405fffff word left in seal_ai.s).
7. vScale / hScale / their guards and tb_timeToParent: marks reworded as plain comments (exact
   pairs now); init$4635 / init$4685 are size-only.
8. State vtables marked in seal_ai.cpp above their classes' Tick fences: CAiSRescued 0x489a70,
   CAiSPursue 0x489af0, CAiSAnimate 0x489b30, CAiSGrenade 0x489b70, CAiSDeploy 0x489bb0, CAiSAction
   0x489bf0; __vt__8CAiState 0x489ab0 is seal_airesponse.cpp's.

## F2's checker items (w47), done here

1. FireWhenReady: `look_dot_threshold` 0.920000017f (0x3f6b851f; was 0.98) with its mark and
   comment; behaviour: the head need only be within 0.92 of the look direction.
2. CreepTick (CSealCtrl): `_close_enough` tolerance 0.0500000008f (0x3d4ccccd, @3546); behaviour:
   the goal direction is reached within 0.05 (was 0.1).
3. FindEnemyNear: the first candidate decides (returned within the radius, else NULL), as
   FindSealInRange; before, a seal out of range was passed over.
4. ChooseWeapon: the score's 1.0 start read through a volatile local (`port:` comment, the form of
   CAiSGrenade::Tick), so `1 - 0.2` is made at run time (0x3f4ccccd) as the release does through
   its stack slot (0x26a2b4 .. 0x26a38c); no 0x3f4ccccc word in ChooseWeapon.
5. AnimSignal: bottom up (the top state last): wording of the mark and comment only.

Read back from the compiled `seal_ai.s` (w47): 0x3f6b851f and 0x3f7ae148 (the GetAimDot test)
in FireWhenReady, 0x3d4ccccd in CreepTick; the one 0x3f4ccccc word left is CAiSGrenade::Tick's.

## Touched outside the range and file

- seal_ai.cpp outside the range: Dump (item 1), F1's marks (items 2, 7, 8), CAiSGrenade::Tick
  (item 6); ResetTrigger (file static) sums in float.
- seal_tasks.cpp (part E's): CTSound::Tick calls PostSoundEvent(250, 0.5); CTStance::Begin /
  End call SetStanceTimer; CTFireMode::Parse clears m_unused; the marks reworded.
- seal_aistate.cpp (unworked): CAiSGoto::Tick's SetRouteType call deleted (compile only, no mark).
- zseal.h: CAiWepHint; PlayAiSound's comment; PostSoundEvent, SetStanceTimer, CanEngageTarget
  declared; SetRouteType and the Dump override gone; m_do_lookaround's comment.
- zai.h: CAiSAction's two overrides; CAiSAnimate's comment.
- w45: zseal.h: CreepTick(float, bool move) in CSealCtrl and CSealCtrlAi; LadderClimbTick void;
  UpdateThrottle, LookAhead, FindEnemyNear, SetTargetEntity declared; FindSealAtLoc,
  FindSealInRange and `struct PATH_LOOKAHEAD` declared before the class; m_last_mode;
  AI_LADDER_FLAGS; m_ladder_flags' comment corrected; SetDebug's declaration gone. zai.h:
  AIM_LADDER. seal_ai.cpp outside the range (compile only, no marks): PreTick's creep call
  `CreepTick(dT, true)` and its "spinner" Output gone; the Debug calls of InitAiBrain,
  OnWeaponHit, OnStateChange, Tick; CAiSAction::Tick's LookAhead call made real (F1's mark
  reworded: "LookAhead 0x26f020, 2 units"). seal_aifollow.cpp (unworked): FollowTick's
  `CreepTick(dT, true)` (the release passes 0 at three of its four calls and a computed bool at
  one: the FollowTick worker decides) and its Debug line with the names table. seal_sensors.cpp
  (unworked): four Debug / Output calls.

## Lines of other notes this work finishes

stage4-zSeal-e.md:95-96 (SetStanceTimer, PostSoundEvent, CAiWepHint bits 14-31; the PlayAiSound
bool); stage4-zSeal-f1.md:188-190 (the same, except aiDeployList).
w45: stage4-zSeal-f1.md:191-192 (m_ladder_flags as a state number and m_mode 7; the new members'
ctor / InitAiBrain values stay the last third's), :193-195 (LadderClimbTick, _look_ahead,
LookAhead), :199-200 (aiDeployList); stage4-followup-no-owner.md:107-110 (_look_ahead's m_dir);
stage4-zSeal.md:288 (init$localstatic4: named as unused in LadderClimbTick's mark); stage4-zSeal.md:341
(CLadderData::m_norm in seal_ai: the rewritten LadderClimbTick has no normal).

## For the last third and other parts

- Hostage anchors: Delete 0x272090 / 0x273b54, Create(4) 0x27207c / 0x274efc, Create(8) 0x274c84,
  Create(9) 0x274c98; InitAiBrain 0x274aec sets bit 17 and bit 13 (m_do_lookaround), clears 15;
  the ctor 0x275350; Tick 0x272750: not read by this part. Done with zSeal (2026-12-10): seal_ai.cpp (anchors, InitAiBrain, ctor, Tick).
- ai_target.cpp: IsTargetValid 0x300940 waits in AcquireAiAware, DoSetStance, SetStanceTimer,
  AttackTick, CanEngageTarget (the alive flag stands in); CAiTarget's release flag bytes. Done with zSeal (2026-12-10): ai_target.cpp:CAiTarget::IsTargetValid.
- seal_aistate.cpp: HasFlags 0x2ef4f0 (row 128; CanEngageTarget's stand-in tests the goto state's
  flags); CAiSScript::OnNotify 0x2ed130 (AnimSignal's cases 1-3 now reach scripts only through it).
- w45, the last third (read, not written): PreTick 0x271290 runs the modes by an 8-case table:
  mode 7 calls LadderClimbTick (0x2719e8), then m_modeTimer += dT and UpdateThrottle (0x271a00)
  instead of the inline ramp; its creep call passes `move` = s0, which is 0 when CheckStuck
  (0x27191c) answers non-zero (then the mode is treated as creep). Until PreTick is written the
  port's AIs stop at a ladder cell in mode 7. Hostage anchors (Create 0x2517a0, Delete 0x251770,
  a2 0): SetAiNetState 0x271f70 Create(4) 0x27207c or Delete 0x272090 by a flag; OnDeath Delete
  0x273b54 after SetAiAware(0, 3); InitAiBrain Create(8) 0x274c84 / Create(9) 0x274c98 by a test,
  Create(4) 0x274efc after 0x2e9ef0. The ctor 0x275350 and Tick 0x272750: not read.
  CAiStuck::Reset is inlined in SetSnoozing too (0x270d78). Done with zSeal (2026-12-10): seal_ai.cpp:PreTick / InitAiBrain / SetAiNetState / OnDeath.
- w45, part G: SetTargetEntity (0x26c890) for CAiSGoto::Tick / CAiSRush::Tick; FindSealInRange for
  CAiSBreach::Tick; FindEnemyNear for CAiSGoto::Tick; the remaining Output / Debug calls (above);
  m_last_mode is read at 0x2f9f30 (release, seal_airesponse.cpp); CAiSPathRecover's m_dest at
  +0xc0. Done with zSeal (2026-12-10): seal_aistate.cpp / seal_airesponse.cpp (part G).
- w45, seal_aifollow.cpp: FollowTick's four CreepTick calls (0x2f387c, 0x2f5610, 0x2f56e0, 0x2f5714
  (release): 0, computed, 0, 0).

## Behaviour risks for stage 5

- Until CAiSScript::OnNotify is written, scripts no longer forget a finished anim or enter /
  leave critical sections on ai::SIGNAL 1-3. Done with zSeal (2026-12-10): seal_aistate.cpp:CAiSScript::OnNotify.
- SEALs never run out of ammunition (30 rounds refilled); AIs no longer pick item 152.
- Awareness spreads only within the buddy's m_awareTimer distance; hand signals added.
- Dead seals stay silent except for death sounds.
- w45: AIs at a ladder cell enter mode 7, which the port's PreTick (last third, unworked) does not
  run yet: they stop there (m8 has no ladders). Path following now turns in place near sharp
  points, creeps only after a clear look-ahead, and relies on the stuck record (UpdateCell /
  UpdateSeal) instead of the stuck timer; CheckStuck has no caller until PreTick is written, so
  STATE_PATHRECO comes only from a restrained seal's drop. Single-fire rifles now wait 8 s. Done with zSeal (2026-12-10): seal_ai.cpp:PreTick (mode 7, CheckStuck).
  between shots (the release's default case); pistols always fire singles; navy seals choose
  their weapon on every new target. The deliberate misses (CAiTarget +0x5d) wait for
  ai_target.cpp. FollowTick passes move = true (the release mostly false). Done with zSeal (2026-12-10): seal_ai.cpp:SelectFireParams (m_miss_count).
- w47: the port's `m_last_mode` is uninitialised until the first SetAiMode (harmless).

## Checks

- srcmarks --check gamez/zSeal: 709 at the start (7f7eb848; 637 after the coordinator's map
  regeneration), 625 after: the remaining range findings are the rows under "Not done"
  (zseal.h:1264's removed-mark finding is older, not this part's).
  --check gamez/zAI ok.
- Sweep 243 of 243; link exit 0, undefined 0, multiple 0.
- audit docblocks, audit source-trace, guard provider, audit source-baseline --strict: ok.
- w45: srcmarks --check gamez/zSeal 625 at the start (part G works at the same time), 402 after:
  none for a row or data row of 0x2676e0 .. 0x270af0 or aiDeployList; the remaining Output /
  Debug findings wait for part G's callers; --check gamez/zAI ok. Sweep 243 of 243, link exit 0,
  undefined 0, multiple 0; the four audits ok. Float words read back from `seal_ai.s` (above).
