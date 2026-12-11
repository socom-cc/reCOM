# Stage 4: gamez/zSeal, part F3b (seal_ai.cpp, release 0x275150 .. 0x277470)

Part F3b of gamez/zSeal: the last source part of the module, the rows of
`src/gamez/zSeal/seal_ai.cpp` from release 0x275150 (11 deviating, 15 new, the exact rows of the
range), the removed prototype functions 0x26bdf0 (SetAiLogEnabled), 0x26be30 (GetAiLog),
0x26c1a0 (get_stance(SEAL_STANCE)), 0x26c750 and 0x26c870 (no source; already clean), the data
rows these functions own or use, the stand-ins earlier parts left for this range, and the
release's AI_LOOK numbering. Worker `socom-release-stage4-w53`, 2026-12-10.

Second agent: `socom-release-stage4-check-k51`, 2026-12-10: all code matches (59 look calls traced to the release's argument loads, every changed function read in full, the stand-in sites, the removed functions); its three findings were marks (the removed `aiLogEnabled` still defined, the new string "WORKING" not called new, one comment), corrected by the coordinator and rechecked by `socom-release-stage4-check-k52`, which also compared every AI state class's release table with its declared virtuals (28 classes) and found one more stale comment (corrected as given): matches the release.

Method: annotated listings of both executables (`build/release/stage4-check-k41/L.py`), every
data reference of every function of the range compared by script (`stage4-w51/strs.py`: no
string or table differs except the new ones below), every look value passed in both
executables collected by script (`build/release/stage4-w53/looks.py`). Floats: 0x3d086595
(0.0333000012, SetAiEnabled) and 0x3c23d70a (0.00999999978, throttleEps) read back from the
compiled unit.

## Layouts

No layout changed. The constructor confirms part F1's CSealCtrlAi layout store by store (the
lookaround record +0x28c, the stuck record +0x2fc, the peek timer +0x338, the fire params
+0x344, the reaction +0x3a8, the state stack +0x3d0 with -1 / 0 at +0xc / +0x10, the path
+0x424, the event +0x538, its queue +0x560, the target +0x574, m_no_target_range +0x5d4, the
AI params +0x5dc, the decays from +0x618, the trigger +0x658, the valves +0x674, the ladder
words +0x3ec / +0x3f0). CAiState's option flags (+0x8) and enum (+0xc) as zai.h has them.

Reads of other parts' classes: none outside written layouts (CSealUnit::GetLeader, CEntity
+0xc0 m_control, CValve m_value).

## Functions

| release | prototype | function | finding; what the source does now |
|---|---|---|---|
| 0x275150 | 0x26afc0 | ~CSealCtrlAi | offsets only, and a state's destructor at vtable +0x38 (was +0x2c); source unchanged |
| 0x275350 | 0x26b1c0 | CSealCtrlAi() | read in full. New: m_lookaround / m_stuck / the stack's two words by their inline constructors (the order of the release); the trigger sum in float (was double); m_dicipline value and goal 1.0 (0x27589c, 0x2758a4); bits 13 (m_do_lookaround) and 15 (m_deep_sleeper) cleared, bit 14 untouched, bits 16-31 by one halfword; no ladder-state byte (the earlier `m_ladder_flags = AIL_SETUP` line removed); m_no_target_range 1.0 moved to the release's place (after m_underfire's goal, 0x2759c8); m_last_mode not set; a new tail: the ladder words' low half and the ladder action cleared, idle when in ladder mode, a goal of type 3 cleared (SetGoalPos / SetGoalDir, the goal timer infinite), the speed 1 (_saturate) |
| 0x275ac0 | 0x26b7e0 | GetStatusString | read in full. GOTO option 0x80: "AMBUSHING" (new string 0x469420); BREACHING below substate 8 (was 7); FOLLOW: a seal that is not its unit's leader under an AI leader shows the leader's word (GetLeader, IsAi, GetSealCtrlAi, then itself); ACTION: "WORKING" when no door opens / closes. The port tests the leader for NULL (the release does not) |
| 0x275ed0 | - | AiStateIs(state, mask) | new (row 115): the top state's enum and its option flags & mask; ComputeVisibility's call made real |
| 0x275f60 | 0x26bb40 | AiStateIs(state) | enum at +0xc; source unchanged |
| 0x275fb0 | 0x26bb90 | GetAiStateEnum | enum at +0xc; source unchanged |
| 0x275fe0 | 0x26bbc0 | SetAiEnabled | read in full. Push with flags 1 (was false); option bit 31 set besides bit 0; without keep StateTick(0.0333) at once; enabled: CBody::ApplyPose 0x1e3dd0 after the pop |
| 0x276370 | 0x26c070 | AcquireDatabaseHandles | read in full. snooze_time -2 (was -3), stored before the count; new: s_unit_spotted 0x48d9e8 cleared; the skill scale 0x48ca08 = 1 + 0.5 x the "ai_difficulty" valve (1 without it; the 0.5 a function-local static 0x48d9fc, guard 0x48da00; the value converted unsigned) and 0x48ca0c = 1 / scale (1 when the scale is not above 0); SetTeammateSoundValve(NULL, 0); s_aiRange0 / s_lookRange Init(0, 0, 0) (inline in the release) |
| 0x276500 | - | SetTeammateSoundValve(ai, value) | new (row 116), a static: NULL ai sets "snd_hutchins", "snd_bailey", "snd_dimone"; else the one of m_handle 1 / 2 / 3; callbacks 1 / 2 on a change (a file-local helper for the four inlined copies) |
| 0x276a10 | 0x26c4b0 | sealai::get_mode | eight modes (was seven): AIM_LADDER "climb" (0x4697f8); the jump table 0x469800 nine entries |
| 0x276ca0 .. 0x277470 | - | 12 compiler-made list instances | CAiSAnimate's two new lists (destructors, erases, inserts, compressed_pair accessors); marks only, sheet 2 rows 346 .. 358 (guess: the names) |

Removed: SetAiLogEnabled, GetAiLog (marks under their fences; the AI log's "%s.ailog" @13914
0x452138, @2555 0x475d78, aiLogFlag 0x475d6c, aiLogFile 0x475d70 named);
get_stance(SEAL_STANCE) 0x26c1a0 (inlined in get_stance(const char *) in both executables: its
body now stands inline in zseal.h, the out-of-line definition deleted). 0x26c750 / 0x26c870
had no source.

Exact pairs: get_valve x2, StopAiSound, PlayAiSound, SetAiAccuracyAngle,
ReleaseDatabaseHandles, get_stance(const char *), get_aiseq, get_state x2 and the small
virtuals: no source change; their strings and tables compared (the get_valve(const char *)
table 0x469530 has the same six entries plus padding: marked deviating there).

## Statics

- 0x48d9e8 `s_unit_spotted` (F2's local static in SetTarget) is now a file static: the release
  clears it in AcquireDatabaseHandles; the mark stands at the new definition.
- 0x48d9fc / 0x48da00: AcquireDatabaseHandles' local 0.5 and its guard.
- 0x48dcc0 / 0x48dcc4: the two lists' empty allocator bytes, named in the inserts' marks.
- Removed and named: aiCameraRangeFilter 0x474f60, aiDebugEnabled 0x475d64 (definitions and
  declarations deleted; no reader in src/); @7708 0x451a10 in CAiSAction::Tick's mark; @4400
  0x474fa0 in ComputeProjectileFireParams' mark; dummy$localstatic3$next 0x476ec8 in
  LadderClimbTick's mark.
- Believed mispaired (marks written as the code shows them, nothing settled): throttleEps
  0x474f54 / 0x48ca10 (the same word, UpdateThrottle 0x270614); and, as F3a listed,
  aiActiveCount 0x475d54 / 0x48d9ec, underfire_hit_delta / 0x48c9ec, underfire_thip_delta /
  0x48c9f0, underfire_threshold / 0x48c9f4 (already marked so by earlier parts).

## AI_LOOK (zai.h renumbered)

From every call in both executables (ClearLook, SetLookDirR, SetLookDirW x2, SetLookPosW) and
SetDefaultLookParams' table: ALL -1, NORMAL 0, TURNING 1, CURIOUS 2 (no release use; guess:
kept), TASK 3 (was 5), EVENT 4 (was 3), FRANTIC 5 (was 6), TARGET 6 (was 7; PreTick's target
look, the prototype's EventTick one; guess), BUDDY 7 (was 8), LOOKAROUND 8 (new; guess: the
name), DEPLOY 9; CORPSE (4) gone. Code that used enumerators by name used only ALL, NORMAL,
TURNING and DEPLOY (unchanged values). Casts replaced: seal_ai.cpp (ClearLook(-1) in InitAiBrain,
PreTick's three TARGET, ConfirmAiState's BUDDY, UpdateThrowFireParams' DEPLOY, CAiSGrenade::Tick's
TASK, CAiSPursue::Tick's two FRANTIC, LookAroundTick's LOOKAROUND), seal_aievent.cpp (EventTick
x2), seal_airesponse.cpp (FRANTIC x2, EVENT x3, NORMAL x1), seal_aiscan.cpp (x2),
seal_aistate.cpp (x4), seal_command.cpp (x1), seal_control.cpp (x3), seal_tasks.cpp (x4).
Left: seal_aifollow.cpp:747, :1208, :1313 (another worker's file during this part).

## Touched outside the range

- seal_ai.cpp outside F3b: OnDeath / InitAiBrain call SetTeammateSoundValve (their marks lose
  "waits for F3b"); SetTarget's local static moved to file scope; UpdateSeal reads s_avoidTime;
  InitAiBrain / PostTick pass SetAiState flags 0; three removed data rows named in F1 / F2 marks.
- seal_aievent.cpp EventTick: s_aiSkillScale (was a 1.0 stand-in).
- seal_aistate.cpp: CAiSScript::Tick s_aiSkillScaleInv; CAiSAvoid::InitAvoid s_avoidTime;
  CAiSAvoid::Tick calls SetGoalPos(5, 5, &loc) (its answer untested, as the release);
  SetAiState(state, flags) passes flags on (mark updated).
- seal_airesponse.cpp CAiSPathRecover::Tick: SetGoalPos(3 / 5, GOAL_RECOVER, cell) x2.
- seal_command.cpp: SetAiState(STATE_HOLD, 0). seal_sensors.cpp ComputeVisibility:
  AiStateIs(STATE_GOTO, 1).
- zseal.h: declarations (AiStateIs overload, SetTeammateSoundValve, SetAiState's flags), the
  four removed statics' declarations, get_stance(SEAL_STANCE) inline.
- zai.h (zAI): AI_LOOK. zentity.h (zEntity): the removed mark under IsAlive's fence.

Lines of other notes this part finishes: stage4-zSeal-f3a.md:71-72, :95-96, :129-131, :135-141;
stage4-zSeal-f1.md:190-191, :207-209, :242-243; stage4-zSeal-f2.md:285, :297;
stage4-zSeal-g.md:107-113, :135-137, :244, :298, :324-325; stage4-zSeal-h1.md:117-120;
stage4-zSeal-h2.md:103; stage4-zSeal-e.md:97, :105, :117.

## Behaviour risks for stage 5

SetAiEnabled now ticks a fresh suspension and applies the body's pose on resume; the skill
scale follows the "ai_difficulty" valve (1 + 0.5 x value) and scales decays, hearing, accuracy
and throw noise; the team-mate sound valves open at InitAiBrain and close at death or mission
load; m_dicipline starts at 1.

## Corrected on the way, not release changes

None.

## After the second agent (2026-12-10)

- `aiLogEnabled` (prototype 0x475d68) is removed in the release: definition and declaration deleted,
  a removed mark under its fence. "WORKING" 0x4694a8 (8 bytes) is a new string with no map row.
- Not left any more: seal_aifollow.cpp's three look casts are `AIL_TASK` / `AIL_NORMAL`.
- The compiler-made list instances are 13 (sheet 2 rows 346 .. 358), not 12. The range's two
  compiler-made deviating rows need no mark: 0x276bd0 `CAiSPursue::CanAttack` (only
  `m_option_flags` +4 -> +8) and 0x276bf0 `~CAiSAnimate` (destroys the two new lists).
- Settled: `throttleEps` 0x48ca10, `aiActiveCount` 0x48d9ec, `diCount` 0x48d9f8 (4 bytes; the new
  0.5 of AcquireDatabaseHandles follows at 0x48d9fc, guard 0x48da00); owners of 0x275ed0 and 0x276500.
- Two leftovers found by the pass over other notes and corrected by the coordinator, both checked
  by k52: `CSealCtrlAi::CanEngageTarget` calls `HasFlags(STATE_GOTO, 0x80)` (0x26bcfc (release)) in
  place of its stand-in; `CAiSGrenade` no longer overrides `CanAttack` (the release's table
  0x489b70 holds CAiState's 0x276b50, true, at +0x20; the prototype's override 0x26c750 is removed).
