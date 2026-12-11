# Stage 4: gamez/zSeal, part F3a (seal_ai.cpp, release 0x270c40 .. 0x275060)

Part F3a of gamez/zSeal: the first half of the last third of `src/gamez/zSeal/seal_ai.cpp` by
release address (25 deviating, 1 new, 5 exact rows), the removed `CSealCtrlAi::Dump` 0x269430
(fence and removed mark checked, no definition or declaration left) and the data rows these
functions own or use. Worker `socom-release-stage4-w51`, 2026-12-10.

Second agent: `socom-release-stage4-check-k50`, 2026-12-10: no mismatch in any of the 26 rows; every function read in full beside the release (none covered by script only), compares traced to their loads in both executables, delay-slot arguments, look values, float words against a compile of the unit; one declared port deviation kept (PostTick's NULL test on the follow master before CSealStats::Rescue); five data pairs settled: matches the release.

Method: w45's helpers copied to `build/release/stage4-w51` (`dr.py` folded diffs, `ls.py`,
`mydata.py` with this range, `elf.py`, `flt3.py`, `cc.sh`, `full.sh`). Every changed function
read in full in the release beside the prototype, compares traced to their loads (delay slots
included), the order of mask / state tests compared. Floats written nine-digit, rounded up:
0xbe99999a (-0.300000012), 0xbdcccccd (-0.100000002), 0x3f733333 (0.949999989), 0x3f666666
(0.899999977; two older spellings 0.899999976 in OnStunDamage corrected), 0x3f4ccccd
(0.800000012); `flt3.py 0x270c40 0x275060`: no compiled word one ULP low (the differences
are inline-expansion artefacts: GetAiAware's range table, DecayTick's 0.005, GCC folding
stun_discipline_factor squared to 0.5625).

## Layouts

No class layout changed. Members used at their written release places: CSealCtrlAi's
m_ladder_flags / m_ladder_action / m_stuck / m_do_lookaround / m_deep_sleeper / m_mode,
CSealCtrl's m_ai_no_wallstop and goal members (+8), CZSealBody's m_hostage_anchor (+36),
m_restrained (+44), m_stats, CAiTarget's m_miss_count (+0x5d, H1's layout).

Reads of other parts' classes: the node's +0x5e bit 6 (tag_NODE_PARAMS bit 22, `m_NOTUSED` in
the prototype layout) set by OnDeath (0x273984 (release)); its reader was not looked for.
`theMission.m_load_ai` (+0xb0) bit 0x1000 read by InitAiBrain.

## Functions done

Deviating:
- SetSnoozing 0x270c40: SUSPENDED pushed with flags 1, options |= 0x80000003 (was 3); both
  ways CAiStuck::Reset inline.
- SetGoalDir 0x270db0: compiler only (sqrtf inline). SetGoalPos 0x270f30, ClearGoal 0x271120:
  source unchanged (CSealCtrl +8).
- PreTick 0x271290: an AI that does not run (suspended and asleep, dead, asleep, snoozing)
  widens the two entity windows scan_range / look_range past its index (helper SkipIdleAi);
  a sleeping AI with an active node calls Dump once (statics 0x48da4c / 0x48da54, guards
  0x48da50 / 0x48da58); the target look moved here from EventTick (look 6: cleared when the
  target is lost, else the target's position while seen or within 2 s, else its last
  position); CheckStuck (new) makes the mode a creep that does not move (`move` = s0,
  0x2719a0); mode 7 calls LadderClimbTick (0x2719e8); the throttle ramp is UpdateThrottle
  (0x271a00); table @11755 0x4693a0 8 cases (the HOLD case's Output @11740 gone);
  logFrameNum 0x475dd8 / init$3102 0x475de0 removed.
- PostMortemPreTick 0x271a70: nothing while aiEnabled is off; no view-cone / recycle-range
  test: with a camera entity the timer runs each frame, a body once fading keeps fading
  (FadeBody helper, 0.75 / s) and is recycled once hidden; its event loses its type while
  fading, a respawning one's too.
- AcquireRemoteAi 0x271da0: RESCUED / FOLLOW pushes flags 0; new controller 1680 bytes.
- SetAiNetState 0x271f70: CreateHostageAnchor(4) 0x27207c / DeleteHostageAnchor 0x272090
  untested; a change to RESCUED counts CSealStats::Rescue in the master's stats.
- GetAiNetState 0x272170, OnMissionEnd 0x274f80, Initalize 0x275060, CreateAiEvent 0x274810:
  source unchanged. CSealCtrl::Dump 0x2735b0: source unchanged (GetPosW call gone).
- PostTick 0x2723c0: m_stance = GetStanceFromState(body state, m_stance) first; the delayed
  stance waits for nothing when the goal is -1; Rescue on the master; CAiStuck::Update(dT,
  NULL, 0) when the record was not reported this video frame; SetAiState a2 0.
- Tick 0x272750: outmatched only by a valid visible target within 250 (static 62500
  0x48da44, guard 0x48da48) and, without courage -1, threat >= 2 x courage; RUSH stacked
  counts as a reaction; rush weight 0.5; decay rates x ai_skill_scale (courage -0.3,
  sight / sensitivity / hearing -0.25, under-fire -0.1), threat -0.5, discipline (new decay)
  -0.75 x skill x 5 for a navy seal else 0; under fire: float compare with the threshold
  (0x48c9f4), courage x 0.95, SetAiAware(3, shot position), SHOTAT flags 0 (0x2733e8); the
  five rate statics and their guards removed; the aware Debug @12446 gone.
- PlayAnim(AnimType) 0x273670: nothing for a dead or falling seal (IsCurrentBlend of
  FallForward01 / FallBackward01). PlayAnim(name) 0x2737f0: compiler only (not inlined).
- OnStateChange 0x273890: source unchanged (@12721, @12722 gone).
- OnDeath 0x2738f0: node +0x5e bit 6 set; death type 7 clears the body's event type; type 3
  and the default line post a voice event (PostSoundEvent 15 / 50, inline in the release);
  SetAiAware(0, 3); DeleteHostageAnchor untested (0x273b54). SetTeammateSoundValve(this, 0)
  at 0x273950 is NOT written (F3b's function): a comment waits there. Done with zSeal (2026-12-10): seal_ai.cpp:OnDeath.
- OnSetHealth 0x273c00: the hurt line 58, PlayAiSound's event 0 (the source already had it,
  unmarked): marked.
- OnStunDamage 0x273c60: navy seals (static 0x48da3c false, guard 0x48da40) and stunned AIs
  get nothing; flashbang and type 2: sight 0.1, hearing 0, courage 0.9, discipline x 0.75
  (0x48ca00), cower anims (zAnim 0x48ce6c .. 0x48ce78) unless behind and beyond 50, sound 66
  (CCharacterType::GetSound); tear gas / smoke: CoughStagger (0x48ce68), sight 0.5,
  SND_COUGH, option 2, discipline x 0.75^2; explosion: sight, hearing 0.1, courage 0.9,
  sound 66, discipline x 0.75; no anim: no push (only a running stun's time raised, dead
  code since a stunned AI returned earlier); STUNNED flags 0 (0x27404c), options
  0x80000000 | 1 / 2. @12946 0x451f68 and @12953 0x451f90 gone.
- OnWeaponHit 0x2741a0: discipline x 0.8 (new 0x48c9f8); only a shooter of another team
  counts: below awareness 3 PushEventState(2, shot, look 0.5 + 0.5, 0x104, 0), under-fire +
  hit delta, the shot kept, valve; the SetAiAware(DIRECTION) gone; @13022 gone.
- OnWeaponEvent 0x274390: the shooter marked hostile in the target list instead of
  SetAiAware(DIRECTION).
- UpdateEventMask 0x274610: start mask -2 (static 0x48da0c, guard 0x48da10); a SEAL takes
  only its own mask, which also drops POINT, CORPSE, DOOR, SURRENDER, GETDOWN, ALARM,
  LIGHTSOFF.
- InitAiBrain 0x274970: see the mark; bit 17 set (0x274aec), bit 15 cleared (0x274b10),
  bit 13 set for SEALs (0x274be4 .. 0x274bf0); anchors Create(8) 0x274c84 (handle 1),
  Create(9) 0x274c98 (handles 2, 3), Create(4) 0x274efc untested; RESTRAINED flags 0
  (0x274e68); SetAiAware(2, NULL), m_miss_count 0 (SEALs); discipline no longer seeded;
  target_delay / skill, stealth x skill, SEAL training 1; SetTeammateSoundValve(this, 1) at
  0x274ca4 waits for F3b. The constructor's m_lookaround etc. are F3b's. Done with zSeal (2026-12-10): seal_ai.cpp:InitAiBrain / CSealCtrlAi().

New: CSealCtrl::SetGoalPos(tolerance, type, cell) 0x271020 (row 114, the user's decision).

Removed: CSealCtrlAi::Dump 0x269430: fence and mark stand, nothing left (checked).

Pushes (a2): SUSPENDED 1 (SetSnoozing); RESCUED 0, FOLLOW 0 (AcquireRemoteAi); SHOTAT 0
(Tick); STUNNED 0 (OnStunDamage); RESTRAINED 0 (InitAiBrain); SetAiState(RESCUED) 0
(PostTick), SetAiState(UNKNOWN) 0 (InitAiBrain).

AI_LOOK uses: PreTick ClearLook / SetLookPosW release 6 (the prototype's AIL_TARGET 7, from
EventTick); InitAiBrain ClearLook(-1).

## Statics

- New marked: 0x48d9ec (aiActiveCount), 0x48c9f0 / 0x48c9f4 (underfire_thip_delta /
  _threshold), 0x48c9f8, 0x48ca00, 0x48ca0c (`ai_skill_scale_inv`), 0x48cee4 (`avoid_time`),
  the function-local 0x48da0c .. 0x48da58 (named in the function marks).
- Believed mispaired: aiActiveCount 0x475d54 = 0x48d9ec; underfire_hit_delta 0x474f44 =
  0x48c9ec (inside pathShortLimit's 4..28 row); underfire_thip_delta 0x474f48 = 0x48c9f0;
  underfire_threshold 0x474f4c = 0x48c9f4. The removed marks say so; the definitions kept.
- 0x48ca08 ai_skill_scale: = 1 + 0.5 x valve "ai_difficulty" (AcquireDatabaseHandles); F1's
  "release 0x48ca08: new" line (no map row: inside underfire_return's 0..16 row) made a plain
  comment, which cleared its finding. 0x48ca0c = 1 / ai_skill_scale. 0x48cee4 = 25.0, never
  written; by its place it may belong to the CAiSAvoid unit. Both declared in zseal.h.

## Touched outside the range

seal_ai.cpp: the comment of 0x48ca08 (above); the underfire_* and aiActiveCount data marks.
zseal.h: the SetGoalPos overload, `extern ai_skill_scale_inv`, `extern avoid_time`.

## For the coordinator and other parts

- Stand-ins to replace: seal_aievent.cpp:171 (`skillScale = 1.0f` -> ai_skill_scale);
  seal_aistate.cpp:1918 (`inv_skill = 1.0f` -> ai_skill_scale_inv); seal_aistate.cpp:1123
  (`avoidTime = 25.0f`) and seal_ai.cpp:8841 (UpdateSeal's 25.0f, F1's) -> avoid_time. Done with zSeal (2026-12-10): seal_aievent.cpp, seal_aistate.cpp, seal_ai.cpp.
- SetGoalPos(tolerance, type, cell) inlined at seal_airesponse.cpp:1786, :1854 and
  seal_aistate.cpp:1204: can call it now. Done with zSeal (2026-12-10): seal_airesponse.cpp:CAiSPathRecover::Tick; seal_aistate.cpp:CAiSAvoid::Tick (SetGoalPos).
- Not this range, seen on the way: throttleEps 0x474f54 (removed in the map) is the new
  0x48ca10 (0.01, read by UpdateThrottle 0x2704c0, F2's): believed mispaired, unmarked.
- SetAiState's flags argument (0x2ef2e0 passes a2 to CanPushAiState): seal_aistate.cpp.
- F3b: SetTeammateSoundValve(CSealCtrlAi *ai, u16 value) 0x276500 (a static: NULL ai sets
  snd_hutchins / snd_bailey / snd_dimone, else the one of m_handle 1 / 2 / 3; MakeCallbacks
  on a change); then OnDeath (0, at 0x273950) and InitAiBrain (1, at 0x274ca4) call it:
  comments wait there. AiStateIs(state, mask) 0x275ed0 is inlined in ComputeVisibility
  (seal_sensors.cpp) until F3b writes it. AcquireDatabaseHandles writes 0x48ca08 / 0x48ca0c. Done with zSeal (2026-12-10): seal_ai.cpp:SetTeammateSoundValve, AiStateIs(state, mask).
  and reads "ai_difficulty" with a function-local 0.5 (0x48d9fc, guard 0x48da00); 0x48d9e8
  byte cleared there.
- Lines of other notes this part finishes: stage4-zSeal.md:34; stage4-zSeal-b.md:145;
  stage4-zSeal-e.md:97; stage4-zSeal-f1.md:165, :190, :196, :201-202, :242;
  stage4-zSeal-f2.md:283-284, :290-298; stage4-zSeal-g.md:135-136, :298.

## Behaviour risks for stage 5

Dead bodies without respawns now fade out with any camera entity after recycle_time; SEALs
hear fewer events; hits of team-mates no longer add under-fire; OnStunDamage pushes nothing
without an anim (CoughStagger must load); the team-mate sound valves stay untouched until
F3b's function exists. The port tests a NULL follow master before Rescue in PostTick (the
release does not).

## The second agent's corrections to this note (k50, 2026-12-10)

- The range has 6 exact rows, not 5: ResetToInitialState, OnRecycleEntity, ContainsPoint, CanScan,
  AnimIsPlaying, OnMissionStart.
- The two SetTeammateSoundValve calls (OnDeath 0, InitAiBrain 1) no longer wait: part F3b wrote them.
- 0x48da0c (UpdateEventMask's start mask, -2) is no map row of its own: it lies inside `_dTI`'s row,
  now settled at 4 bytes. `navyseal_ignore$2780` (0x48da24 / 0x475d98) is the same object in both
  (settled); so are `underfire_hit_delta` 0x48c9ec, `underfire_thip_delta` 0x48c9f0 and
  `underfire_threshold` 0x48c9f4 (their marks are plain comments or `deviating` now).
- Float comparison: the release-only words 2.0 / 1.5 / 0.005 are data loads (0x48c9ec, 0x48c9f0,
  0x48c9f4, DecayTick's epsilon), and 300, 999999 and 3.0 are words GCC drops or folds.
